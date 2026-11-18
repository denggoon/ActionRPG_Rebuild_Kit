"""무릎 중심의 종아리 움직임과 정면 기준 고개 인사 범위를 검사한다."""
import unreal,json,math
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
assets=json.loads((root/'Docs/Characters/NPCAnimation/assets.json').read_text(encoding='utf-8'))
report={'passed':True,'roles':{}}
def transform(pose,bone):
    return unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD)
def angular_error(a,b):
    return math.degrees(2*math.acos(min(1,abs(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w))))
clip=unreal.load_asset(assets['Child']['idle']);angles={'Left':[],'Right':[]};ankle_relative={'Left':[],'Right':[]};knees={'Left':[],'Right':[]}
for i in range(85):
    pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.sequence_length*i/84,unreal.AnimPoseEvaluationOptions())
    hip=transform(pose,'Hips').translation
    for side in angles:
        knee=transform(pose,side+'Leg');ankle=transform(pose,side+'Foot')
        vector=ankle.translation-knee.translation
        angles[side].append(math.degrees(math.atan2(vector.y,-vector.z)))
        knees[side].append(knee.translation-hip)
        q=knee.rotation
        ankle_relative[side].append(unreal.Quat(-q.x,-q.y,-q.z,q.w)*ankle.rotation)
child={}
for side,values in angles.items():
    pivot_error=max((point-knees[side][0]).length() for point in knees[side])
    ankle_error=max(angular_error(value,ankle_relative[side][0]) for value in ankle_relative[side])
    child[side]={'shin_range_degrees':max(values)-min(values),'shin_min_degrees':min(values),'shin_max_degrees':max(values),'knee_pivot_error_cm':pivot_error,'ankle_relative_angle_change_degrees':ankle_error}
    report['passed'] &= max(values)-min(values)>35 and pivot_error<.1 and ankle_error<.1
report['roles']['Child']=child
for role in ['Blacksmith','Guard','Market','Innkeeper']:
    mesh=unreal.load_asset(assets[role]['mesh']);reference=unreal.AnimPoseExtensions.get_reference_pose(mesh.skeleton)
    clip=unreal.load_asset(f'/Game/Characters/NPC/Ambient/{role}/Animations/A_{role}_Acknowledging')
    baseline=transform(reference,'Head').rotation;head_angles=[];spine_errors=[]
    for i in range(85):
        pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.sequence_length*i/84,unreal.AnimPoseEvaluationOptions())
        head_angles.append(angular_error(transform(pose,'Head').rotation,baseline))
        spine_errors.append(angular_error(transform(pose,'Spine2').rotation,transform(reference,'Spine2').rotation))
    row={'nod_peak_degrees':max(head_angles),'start_head_error_degrees':head_angles[0],'end_head_error_degrees':head_angles[-1],'spine_error_degrees':max(spine_errors)}
    report['passed'] &= 5<max(head_angles)<12.2 and head_angles[0]<.1 and head_angles[-1]<1 and max(spine_errors)<.1
    report['roles'][role]=row
(root/'Docs/Characters/NPCAnimation/gesture-refinement-verification.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
assert report['passed'],report
print('NPC_GESTURE_REFINEMENT_VERIFIED_OK')
