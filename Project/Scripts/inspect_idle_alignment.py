"""정면 기준 골반·척추·머리와 양 어깨의 좌우 기울기를 비교한다."""
import json
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve()
clip=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_Idle')
reference=unreal.AnimPoseExtensions.get_reference_pose(clip.get_editor_property('skeleton'))
report={}
for name,pose in [('reference',reference)]+[(str(t),unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,t,unreal.AnimPoseEvaluationOptions())) for t in [0,2,4,6,8]]:
    report[name]={}
    for bone in ['Hips','Spine02','Spine01','Spine','neck','Head','LeftShoulder','RightShoulder','LeftArm','RightArm','LeftFoot','RightFoot','headfront']:
        transform=unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD)
        report[name][bone]={'position':list(transform.translation.to_tuple()),'rotation':list(transform.rotation.to_tuple())}
output=root/'Docs/Animation/UprightIdle'
output.mkdir(parents=True,exist_ok=True)
(output/'before.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('IDLE_ALIGNMENT',report)

