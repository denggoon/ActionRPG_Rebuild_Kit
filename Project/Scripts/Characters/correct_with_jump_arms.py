"""위드의 상승·공중·착지 팔 동작을 같은 자세 흐름으로 베이크한다."""
import hashlib
import json
import math
import runpy
import shutil
from pathlib import Path

import unreal

ROOT=Path(unreal.Paths.project_dir()).resolve()
HELPERS=runpy.run_path(str(ROOT/'Scripts/Characters/correct_jump_posture.py'))
inverse,mix,between,smooth=[HELPERS[name] for name in ['inverse','mix','between','smooth']]
ARM_BONES=[side+name for side in ['Left','Right'] for name in ['Shoulder','Arm','ForeArm','Hand']]


def configure(jump,fall,landing,idle):
    options=unreal.AnimPoseEvaluationOptions()
    world=lambda pose,bone:unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD)
    local=lambda pose,bone:unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.LOCAL)
    anchor=unreal.AnimPoseExtensions.get_anim_pose_at_time(idle,.2,options)
    for clip,label in [(jump,'JumpStart'),(fall,'Fall'),(landing,'Landing')]:
        count=clip.get_editor_property('data_model_interface').get_number_of_keys()
        times=[clip.sequence_length*i/(count-1) for i in range(count)]
        poses=[unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,time,options) for time in times]
        tracks={bone:([],[],[]) for bone in ARM_BONES}
        for time,pose in zip(times,poses):
            elapsed=time/clip.get_editor_property('rate_scale')
            alpha=smooth(elapsed/.18) if label=='JumpStart' else 1 if label=='Fall' else 1-smooth(elapsed/.30)
            for side in ['Left','Right']:
                sign=1 if world(anchor,side+'Arm').translation.x>world(anchor,'Spine').translation.x else -1
                upper_direction=unreal.Vector(sign*math.sin(math.radians(58)),.12,-math.cos(math.radians(58)))
                lower_direction=unreal.Vector(sign*math.sin(math.radians(46)),.24,-math.cos(math.radians(46)))
                upper_anchor=world(anchor,side+'Arm')
                elbow_anchor=world(anchor,side+'ForeArm')
                hand_anchor=world(anchor,side+'Hand')
                upper_air=between(elbow_anchor.translation-upper_anchor.translation,upper_direction)*upper_anchor.rotation
                lower_air=between(hand_anchor.translation-elbow_anchor.translation,lower_direction)*elbow_anchor.rotation
                upper=mix(upper_anchor.rotation,upper_air,alpha)
                lower=mix(elbow_anchor.rotation,lower_air,alpha)
                shoulder=world(pose,'Spine').rotation*local(anchor,side+'Shoulder').rotation
                rotations={side+'Shoulder':local(anchor,side+'Shoulder').rotation,
                           side+'Arm':inverse(shoulder)*upper,
                           side+'ForeArm':inverse(upper)*lower,
                           side+'Hand':local(anchor,side+'Hand').rotation}
                for bone,rotation in rotations.items():
                    old=local(pose,bone)
                    positions,rotations_out,scales=tracks[bone]
                    positions.append(old.translation)
                    rotations_out.append(rotation)
                    scales.append(old.scale3d)
        controller=clip.get_editor_property('controller')
        controller.open_bracket('상승 중 팔 벌리기와 착지 후 회수 연결',False)
        for bone,(positions,rotations,scales) in tracks.items():
            assert controller.set_bone_track_keys(bone,positions,rotations,scales,False),bone
        controller.close_bracket(False)
        assert unreal.EditorAssetLibrary.save_loaded_asset(clip,False)


def main():
    folder=ROOT/'Docs/Characters/With/JumpArms'
    folder.mkdir(parents=True,exist_ok=True)
    definitions=[]
    for suffix in ['3_5','4_0','4_3','4_5']:
        variant='V_'+suffix+('_Final' if suffix=='3_5' else '')
        base=f'/Game/Characters/With/Variants/{variant}/Animation/A_With_{suffix}_'
        definitions.append({'variant':suffix,'base':base})
    targets={('Content'+(d['base']+name)[5:]+'.uasset') for d in definitions for name in ['JumpStart','Fall','Landing']}
    digest=lambda path:hashlib.sha256(path.read_bytes()).hexdigest()
    files=list((ROOT/'Content/Characters').rglob('*.uasset'))+[ROOT/'Source/MMO/TestLevelCharacter.cpp',ROOT/'Source/MMO/CharacterLocomotionAnimInstance.cpp']
    protected={p.relative_to(ROOT).as_posix():digest(p) for p in files if p.relative_to(ROOT).as_posix() not in targets}
    options=unreal.AnimPoseEvaluationOptions()
    samples=[]
    body_bones=['Hips','Spine02','Spine01','Spine','neck','Head','LeftUpLeg','LeftLeg','LeftFoot','RightUpLeg','RightLeg','RightFoot']
    def body(clip):
        return [[unreal.AnimPoseExtensions.get_bone_pose(
            unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.sequence_length*i/24,options),bone,unreal.AnimPoseSpaces.WORLD)
                 for bone in body_bones] for i in range(25)]
    for definition in definitions:
        clips=[unreal.load_asset(definition['base']+name) for name in ['JumpStart','Fall','Landing','Idle']]
        original=[body(clip) for clip in clips[:3]]
        for name in ['JumpStart','Fall','Landing']:
            disk=ROOT/('Content'+(definition['base']+name)[5:]+'.uasset')
            backup=ROOT/'Saved/WithJumpArmsPrevious'/disk.relative_to(ROOT)
            backup.parent.mkdir(parents=True,exist_ok=True)
            if not backup.exists():shutil.copy2(disk,backup)
        configure(*clips)
        position_error=0
        rotation_error=0
        for clip,before in zip(clips[:3],original):
            for a,b in zip(before,body(clip)):
                for old,new in zip(a,b):
                    position_error=max(position_error,(old.translation-new.translation).length())
                    x,y=old.rotation,new.rotation
                    rotation_error=max(rotation_error,2*math.degrees(math.acos(min(1,abs(x.x*y.x+x.y*y.y+x.z*y.z+x.w*y.w)))))
        assert position_error<.01 and rotation_error<.1,(position_error,rotation_error)
        samples.append({**definition,'body_position_error_cm':position_error,'body_rotation_error_degrees':rotation_error})
    assert all(digest(ROOT/path)==value for path,value in protected.items()),'팔 수정 대상 밖 파일 변경'
    (folder/'preservation.json').write_text(json.dumps({'passed':True,'protected_hashes':protected,'variants':samples},ensure_ascii=False,indent=2),encoding='utf-8')
    unreal.log('WITH_JUMP_ARMS_APPLIED')


if __name__=='__main__':main()
