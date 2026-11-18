"""체형별 대기 자세의 머리 정면 방향과 원본·베이크 차이를 조사한다."""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve();rows={}
for suffix in ['3_5','4_0','4_3','4_5']:
    folder='/Game/Characters/With/Variants/V_'+suffix+('_Final' if suffix=='3_5' else '')
    mesh=unreal.load_asset(folder+'/SK_With_'+suffix)
    reference=unreal.AnimPoseExtensions.get_reference_pose(mesh.get_editor_property('skeleton'))
    head=unreal.AnimPoseExtensions.get_bone_pose(reference,'Head',unreal.AnimPoseSpaces.WORLD)
    q=head.rotation;local=unreal.Quat(-q.x,-q.y,-q.z,q.w).rotate_vector(unreal.Vector(0,1,0))
    samples=[]
    for path in ['/Male/A_With_'+suffix+'_Idle','/Animation/A_With_'+suffix+'_Idle','/Animation/A_With_'+suffix+'_Walk','/Animation/A_With_'+suffix+'_GuardBlockingIdle']:
        clip=unreal.load_asset(folder+path)
        pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,.2,unreal.AnimPoseEvaluationOptions())
        transform=unreal.AnimPoseExtensions.get_bone_pose(pose,'Head',unreal.AnimPoseSpaces.WORLD)
        direction=transform.rotation.rotate_vector(local)
        samples.append({'path':path,'transform':str(transform),'face_direction':[direction.x,direction.y,direction.z]})
    rows[suffix]=samples
(root/'Saved/WithHeadPoseAudit.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
print('WITH_HEAD_POSE_AUDIT',rows)
