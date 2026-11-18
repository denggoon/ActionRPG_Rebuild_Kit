"""위드의 대기 모션에서 숨쉬기와 시선 변화는 보존하며 목·상체의 평균 자세를 세운다."""
import unreal,json,math
from pathlib import Path

ROOT=Path(unreal.Paths.project_dir()).resolve()

def inverse(q):
    return unreal.Quat(-q.x,-q.y,-q.z,q.w)

def pitch_rotation(degrees):
    angle=math.radians(degrees)*.5
    return unreal.Quat(math.sin(angle),0,0,math.cos(angle))

def pitch(direction):
    return math.degrees(math.atan2(direction.z,math.hypot(direction.x,direction.y)))

def correct_idle(mesh,clip):
    reference=unreal.AnimPoseExtensions.get_reference_pose(mesh.get_editor_property('skeleton'))
    head_reference=unreal.AnimPoseExtensions.get_bone_pose(reference,'Head',unreal.AnimPoseSpaces.WORLD)
    face=inverse(head_reference.rotation).rotate_vector(unreal.Vector(0,1,0))
    model=clip.get_editor_property('data_model_interface')
    count=model.get_number_of_keys()
    options=unreal.AnimPoseEvaluationOptions()
    # 편집 전에 모든 프레임을 읽어 쓰는 중간 상태가 다음 프레임에 섞이지 않게 한다.
    poses=[unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.sequence_length*i/(count-1),options) for i in range(count)]
    world=lambda pose,bone:unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD)
    local=lambda pose,bone:unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.LOCAL)
    def slope(pose,lower,upper):
        d=world(pose,upper).translation-world(pose,lower).translation
        return math.degrees(math.atan2(d.y,d.z))
    before=[pitch(world(p,'Head').rotation.rotate_vector(face)) for p in poses]
    chest=sum(slope(p,'Spine','neck') for p in poses)/count
    neck=sum(slope(p,'neck','Head') for p in poses)/count
    gaze=1.0-sum(before)/count
    corrections={'Spine':pitch_rotation(chest),'neck':pitch_rotation(neck),'Head':pitch_rotation(gaze)}
    parents={'Spine':'Spine01','neck':'Spine','Head':'neck'}
    tracks={}
    for bone in parents:
        positions=[];rotations=[];scales=[]
        for pose in poses:
            old=local(pose,bone)
            parent=parents[bone]
            parent_rotation=world(pose,parent).rotation
            if parent in corrections:
                parent_rotation=corrections[parent]*parent_rotation
            desired=corrections[bone]*world(pose,bone).rotation
            positions.append(old.translation);scales.append(old.scale3d)
            rotations.append(inverse(parent_rotation)*desired)
        tracks[bone]=(positions,rotations,scales)
    controller=clip.get_editor_property('controller')
    controller.open_bracket('대기 목·상체 자세 보정',False)
    for bone,(positions,rotations,scales) in tracks.items():
        assert controller.set_bone_track_keys(bone,positions,rotations,scales,False),bone
    controller.close_bracket(False)
    assert unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
    after_poses=[unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.sequence_length*i/(count-1),options) for i in range(count)]
    after=[pitch(world(p,'Head').rotation.rotate_vector(face)) for p in after_poses]
    neck_lean=[slope(p,'neck','Head') for p in after_poses]
    foot_error=max((world(a,bone).translation-world(b,bone).translation).length() for a,b in zip(poses,after_poses) for bone in ['Hips','LeftFoot','RightFoot'])
    assert abs(sum(after)/len(after)-1)<.1 and max(abs(v) for v in after)<5,(clip.get_name(),after)
    assert max(abs(v) for v in neck_lean)<3.5,(clip.get_name(),neck_lean)
    assert foot_error<.01,(clip.get_name(),foot_error)
    row={'clip':clip.get_path_name(),'frames':count,'duration':clip.sequence_length,
         'correction_degrees':{'upper_spine':chest,'neck':neck,'head_component':gaze},
         'before_gaze_pitch_degrees':{'min':min(before),'mean':sum(before)/count,'max':max(before)},
         'after_gaze_pitch_degrees':{'min':min(after),'mean':sum(after)/len(after),'max':max(after)},
         'after_neck_lean_degrees':{'min':min(neck_lean),'max':max(neck_lean)},'unchanged_pelvis_feet_max_error_cm':foot_error}
    return row

def main():
    rows={}
    for suffix in ['3_5','4_0','4_3','4_5']:
        folder='/Game/Characters/With/Variants/V_'+suffix+('_Final' if suffix=='3_5' else '')
        mesh=unreal.load_asset(folder+'/SK_With_'+suffix)
        source=unreal.load_asset(folder+'/Male/A_With_'+suffix+'_Idle')
        path=folder+'/Animation/A_With_'+suffix+'_Idle'
        # 보정 전 원본에서 매번 재생성해 보정 각도가 누적되지 않도록 한다.
        assert unreal.LocomotionAnimationEditorLibrary.bake_in_place_clip(source,path,0,min(8.266667,source.sequence_length),1,False,False)
        rows[suffix]=correct_idle(mesh,unreal.load_asset(path))
    (ROOT/'Docs/Characters/With/idle-posture-correction.json').write_text(json.dumps({'reviewed':'2026-11-06','variants':rows},ensure_ascii=False,indent=2),encoding='utf-8')
    print('WITH_IDLE_POSTURE_CORRECTED',rows)

if __name__=='__main__':
    main()
