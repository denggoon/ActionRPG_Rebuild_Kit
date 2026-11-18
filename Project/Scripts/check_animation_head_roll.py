"""얼굴 정면 축을 중심으로 한 머리의 좌우 기울기를 검사한다."""
import json
import math
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve()
report={'motions':{}}
for name in ['Idle','Walk','Run','JumpStart','Fall','Landing']:
    clip=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_'+name)
    ref=unreal.AnimPoseExtensions.get_reference_pose(clip.get_editor_property('skeleton'))
    head_ref=unreal.AnimPoseExtensions.get_bone_pose(ref,'Head',unreal.AnimPoseSpaces.WORLD)
    front_ref=unreal.AnimPoseExtensions.get_bone_pose(ref,'headfront',unreal.AnimPoseSpaces.WORLD)
    def unit(v):
        return v/math.sqrt(v.x*v.x+v.y*v.y+v.z*v.z)
    def dot(a,b):
        return a.x*b.x+a.y*b.y+a.z*b.z
    def cross(a,b):
        return unreal.Vector(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x)
    inverse=unreal.Quat(-head_ref.rotation.x,-head_ref.rotation.y,-head_ref.rotation.z,head_ref.rotation.w)
    local_up=inverse.rotate_vector(unreal.Vector(0,0,1))
    samples=[]
    for frame in range(61):
        pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.sequence_length*frame/60,unreal.AnimPoseEvaluationOptions())
        head=unreal.AnimPoseExtensions.get_bone_pose(pose,'Head',unreal.AnimPoseSpaces.WORLD)
        front=unreal.AnimPoseExtensions.get_bone_pose(pose,'headfront',unreal.AnimPoseSpaces.WORLD)
        face=unit(front.translation-head.translation)
        up=head.rotation.rotate_vector(local_up)
        up=unit(up-face*dot(up,face))
        desired=unit(unreal.Vector(0,0,1)-face*face.z)
        roll=math.degrees(math.atan2(dot(face,cross(desired,up)),dot(desired,up)))
        samples.append({'time':clip.sequence_length*frame/60,'roll_deg':roll})
    report['motions'][name]={'minimum_roll_deg':min(x['roll_deg'] for x in samples),'maximum_roll_deg':max(x['roll_deg'] for x in samples),'maximum_absolute_roll_deg':max(abs(x['roll_deg']) for x in samples),'samples':samples}
report['passed']=all(x['maximum_absolute_roll_deg']<0.2 for x in report['motions'].values())
before='-CaptureRollBefore' in unreal.SystemLibrary.get_command_line()
(root/'Docs/Porting/SeoyoonLocomotion'/('head-roll-before.json' if before else 'head-roll-verification.json')).write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('HEAD_ROLL_CHECK',report['passed'])
if not before:
    assert report['passed']

