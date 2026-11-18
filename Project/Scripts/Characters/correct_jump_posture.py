"""빠른 도약 뒤에 원본의 자연스러운 공중 다리 접기를 연결한다."""
import hashlib
import json
import math
import shutil
from pathlib import Path

import unreal

ROOT = Path(unreal.Paths.project_dir()).resolve()


def inverse(q):
    return unreal.Quat(-q.x, -q.y, -q.z, q.w)


def normalized(v):
    return v / max(v.length(), 1e-8)


def between(a, b):
    a, b = normalized(a), normalized(b)
    dot = a.x*b.x + a.y*b.y + a.z*b.z
    cross = unreal.Vector(a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x)
    length = math.sqrt(cross.length()**2 + (1+dot)**2)
    assert length > 1e-5, '반대 방향의 본 회전은 별도 축이 필요합니다.'
    return unreal.Quat(cross.x/length, cross.y/length, cross.z/length, (1+dot)/length)


def mix(a, b, alpha):
    sign = 1 if a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w >= 0 else -1
    values = [(1-alpha)*x + alpha*y*sign for x, y in zip([a.x,a.y,a.z,a.w], [b.x,b.y,b.z,b.w])]
    length = math.sqrt(sum(x*x for x in values))
    return unreal.Quat(*(x/length for x in values))


def smooth(value):
    t = max(0, min(1, value))
    return t*t*(3-2*t)


def correct_pair(jump, fall, idle):
    options = unreal.AnimPoseEvaluationOptions()
    world = lambda pose, bone: unreal.AnimPoseExtensions.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.WORLD)
    local = lambda pose, bone: unreal.AnimPoseExtensions.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.LOCAL)
    count = jump.get_editor_property('data_model_interface').get_number_of_keys()
    poses = [unreal.AnimPoseExtensions.get_anim_pose_at_time(jump, jump.sequence_length*i/(count-1), options) for i in range(count)]
    air_pose = poses[-1]
    anchor = unreal.AnimPoseExtensions.get_anim_pose_at_time(idle, .2, options)
    bones = ['Hips', 'Spine02', 'neck', 'Head']
    for side in ['Left', 'Right']:
        bones += [side+name for name in ['UpLeg', 'Leg', 'Foot', 'ToeBase', 'Shoulder', 'Arm', 'ForeArm', 'Hand']]
    tracks = {bone: ([], [], []) for bone in bones}
    for i, pose in enumerate(poses):
        elapsed = i/(count-1)*.18
        extension = smooth(elapsed/.07)
        settle = smooth((elapsed-.095)/.085)
        upper_angle = math.radians(18*(1-extension) + 4*extension)
        lower_angle = math.radians(-17*(1-extension) - 6*extension)
        desired_upper = unreal.Vector(0, math.sin(upper_angle), -math.cos(upper_angle))
        desired_lower = unreal.Vector(0, math.sin(lower_angle), -math.cos(lower_angle))
        rotations = {}
        positions = {}
        hips = local(pose, 'Hips')
        leg_length = (world(anchor,'LeftUpLeg').translation-world(anchor,'LeftLeg').translation).length() + (world(anchor,'LeftLeg').translation-world(anchor,'LeftFoot').translation).length()
        positions['Hips'] = unreal.Vector(hips.translation.x, hips.translation.y,
            world(anchor,'Hips').translation.z - leg_length*(.045*(1-extension)+.008*extension))
        torso = world(pose,'Head').translation-world(pose,'Spine02').translation
        tilt = math.radians(8*(1-extension)+4*extension+2*settle)
        correction = between(torso, unreal.Vector(0,math.sin(tilt),math.cos(tilt)))
        spine_world = correction*world(pose,'Spine02').rotation
        rotations['Spine02'] = inverse(world(pose,'Hips').rotation)*spine_world
        # 대기의 바른 시선을 기준으로 점프의 작은 고개 움직임만 남긴다.
        neck_world = mix(world(anchor,'neck').rotation,world(pose,'neck').rotation,.2)
        head_world = mix(world(anchor,'Head').rotation,world(pose,'Head').rotation,.2)
        rotations['neck'] = inverse(correction*world(pose,'Spine').rotation)*neck_world
        rotations['Head'] = inverse(neck_world)*head_world
        for side in ['Left', 'Right']:
            hip = world(pose,side+'UpLeg')
            knee = world(pose,side+'Leg')
            foot = world(pose,side+'Foot')
            air_hip=world(air_pose,side+'UpLeg')
            air_knee=world(air_pose,side+'Leg')
            air_foot=world(air_pose,side+'Foot')
            # 먼저 몸을 편 뒤 원본의 비대칭 다리 접기로 이어 뛰는 인상을 살린다.
            upper_direction=normalized(desired_upper*(1-settle)+normalized(air_knee.translation-air_hip.translation)*settle)
            lower_direction=normalized(desired_lower*(1-settle)+normalized(air_foot.translation-air_knee.translation)*settle)
            upper_world = between(knee.translation-hip.translation,upper_direction)*hip.rotation
            lower_world = between(foot.translation-knee.translation,lower_direction)*knee.rotation
            rotations[side+'UpLeg'] = inverse(world(pose,'Hips').rotation)*upper_world
            rotations[side+'Leg'] = inverse(upper_world)*lower_world
            rotations[side+'Foot'] = inverse(lower_world)*mix(world(anchor,side+'Foot').rotation,air_foot.rotation,settle)
            rotations[side+'ToeBase'] = mix(local(anchor,side+'ToeBase').rotation,local(air_pose,side+'ToeBase').rotation,settle)
            for name in ['Shoulder','Arm','ForeArm','Hand']:
                bone = side+name
                rotations[bone] = mix(local(pose,bone).rotation,local(anchor,bone).rotation,.65)
        for bone, (positions_out,rotations_out,scales_out) in tracks.items():
            old = local(pose,bone)
            positions_out.append(positions.get(bone,old.translation))
            rotations_out.append(rotations.get(bone,old.rotation))
            scales_out.append(old.scale3d)
    controller = jump.get_editor_property('controller')
    controller.open_bracket('도약 초반과 공중 연결 자세 보정',False)
    for bone,(positions,rotations,scales) in tracks.items():
        assert controller.set_bone_track_keys(bone,positions,rotations,scales,False),bone
    controller.close_bracket(False)
    jump.set_editor_property('rate_scale',jump.sequence_length/.18)
    end_pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(jump,jump.sequence_length,options)
    fall_count = fall.get_editor_property('data_model_interface').get_number_of_keys()
    names = fall.get_editor_property('data_model_interface').get_bone_track_names()
    controller = fall.get_editor_property('controller')
    controller.open_bracket('도약 끝 자세를 공중 유지에 연결',False)
    for bone in names:
        value = local(end_pose,bone)
        assert controller.set_bone_track_keys(bone,[value.translation]*fall_count,[value.rotation]*fall_count,[value.scale3d]*fall_count,False),bone
    controller.close_bracket(False)
    assert unreal.EditorAssetLibrary.save_loaded_asset(jump,False)
    assert unreal.EditorAssetLibrary.save_loaded_asset(fall,False)


def main():
    folder = ROOT/'Docs/Characters/JumpPosture'
    folder.mkdir(parents=True,exist_ok=True)
    definitions = [('Seoyoon','/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_',
                    '/Game/Characters/Seoyoon/Locomotion/Retargeted/A_Seoyoon_Jump')]
    for suffix in ['3_5','4_0','4_3','4_5']:
        variant='V_'+suffix+('_Final' if suffix=='3_5' else '')
        base=f'/Game/Characters/With/Variants/{variant}'
        definitions.append(('With_'+suffix,base+'/Animation/A_With_'+suffix+'_',base+'/Male/A_With_'+suffix+'_Jump'))
    targets = {Path('Content'+(base+name)[5:]+'.uasset').as_posix() for tag,base,_ in definitions for name in (['JumpStart','Fall'] if tag=='Seoyoon' else ['JumpStart','Fall','Landing'])}
    digest=lambda path:hashlib.sha256(path.read_bytes()).hexdigest()
    protected=list((ROOT/'Content/Characters').rglob('*.uasset'))+[ROOT/'Source/MMO/TestLevelCharacter.cpp',ROOT/'Source/MMO/CharacterLocomotionAnimInstance.cpp']
    hashes={p.relative_to(ROOT).as_posix():digest(p) for p in protected if p.relative_to(ROOT).as_posix() not in targets}
    rows=[]
    for tag,base,source_path in definitions:
        for name in ['JumpStart','Fall']:
            disk=ROOT/('Content'+(base+name)[5:]+'.uasset')
            backup=ROOT/'Saved/JumpPosturePrevious'/disk.relative_to(ROOT)
            backup.parent.mkdir(parents=True,exist_ok=True)
            if not backup.exists():shutil.copy2(disk,backup)
        source=unreal.load_asset(source_path)
        assert unreal.LocomotionAnimationEditorLibrary.bake_in_place_clip(source,base+'JumpStart',.2,.8,1.6,False,True)
        assert unreal.LocomotionAnimationEditorLibrary.bake_in_place_clip(source,base+'Fall',.8,.8,1,True,False)
        jump,fall,idle=[unreal.load_asset(base+name) for name in ['JumpStart','Fall','Idle']]
        if tag=='Seoyoon':
            profile=json.loads((ROOT/'Scripts/AnimationProfiles/Seoyoon.json').read_text(encoding='utf-8'))
            settings=unreal.AnimationPostureSettings()
            for field,value in profile['posture'].items():
                words=field.split('_');settings.set_editor_property('_'+words[0]+''.join(w.capitalize() for w in words[1:]),value)
            assert unreal.AnimationPostureBaker.bake_posture(jump,settings)
        correct_pair(jump,fall,idle)
        if tag!='Seoyoon':
            import runpy
            runpy.run_path(str(ROOT/'Scripts/Characters/correct_with_jump_arms.py'))['configure'](jump,fall,unreal.load_asset(base+'Landing'),idle)
        rows.append({'character':tag,'jump':jump.get_path_name(),'fall':fall.get_path_name()})
    assert all(digest(ROOT/path)==value for path,value in hashes.items()),'수정 대상 밖 변경 감지'
    (folder/'preservation.json').write_text(json.dumps({'passed':True,'protected_hashes':hashes,'clips':rows},ensure_ascii=False,indent=2),encoding='utf-8')
    print('JUMP_POSTURE_APPLIED',len(rows))


if __name__=='__main__':
    main()



