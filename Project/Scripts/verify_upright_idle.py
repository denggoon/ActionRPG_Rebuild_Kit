"""기본 대기의 상체 정렬과 발 접지·동작 경계 연결을 확인한다."""
import json
import math
import runpy
import shutil
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
output=root/'Docs/Animation/UprightIdle'
clip=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_Idle')
options=unreal.AnimPoseEvaluationOptions()
reference=unreal.AnimPoseExtensions.get_reference_pose(clip.get_editor_property('skeleton'))
head_reference=unreal.AnimPoseExtensions.get_bone_pose(reference,'Head',unreal.AnimPoseSpaces.WORLD).rotation
head_up=unreal.Quat(-head_reference.x,-head_reference.y,-head_reference.z,head_reference.w).rotate_vector(unreal.Vector(0,0,1))
def transform(pose,bone):
    return unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD)
samples=[]
for frame in range(round(clip.sequence_length*60)+1):
    time=min(frame/60,clip.sequence_length)
    pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,time,options)
    delta=transform(pose,'neck').translation-transform(pose,'Hips').translation
    lean=abs(math.degrees(math.atan2(delta.x,delta.z)))
    shoulder=abs(transform(pose,'LeftArm').translation.z-transform(pose,'RightArm').translation.z)*1.6
    up=transform(pose,'Head').rotation.rotate_vector(head_up)
    roll=abs(math.degrees(math.atan2(up.x,up.z)))
    samples.append({'time':time,'torso_lean_deg':lean,'shoulder_height_difference_cm':shoulder,'head_roll_deg':roll})
maximum={key:max(row[key] for row in samples) for key in ['torso_lean_deg','shoulder_height_difference_cm','head_roll_deg']}
base=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,0,options)
boundaries=[]
paths=['/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_Landing']
paths+=['/Game/Characters/Seoyoon/IdleVariations/Animations/A_Seoyoon_'+name for name in ['DwarfIdle','DwarfIdleOne','DwarfIdleTwo','Happy','Bashful']]
for path in paths:
    sequence=unreal.load_asset(path)
    for time in ([0,sequence.sequence_length] if 'IdleVariations' in path else [sequence.sequence_length]):
        pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(sequence,time,options)
        difference=max((transform(pose,bone).translation-transform(base,bone).translation).length()*1.6 for bone in ['Head','LeftArm','RightArm','LeftHand','RightHand'])
        boundaries.append({'clip':path,'time':time,'position_difference_cm':difference,'passed':difference<0.2})
passed=maximum['torso_lean_deg']<1.3 and maximum['shoulder_height_difference_cm']<1.5 and maximum['head_roll_deg']<1 and all(row['passed'] for row in boundaries)
report={'passed':passed,'maximum':maximum,'boundaries':boundaries}
(output/'alignment-verification.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('UPRIGHT_ALIGNMENT_CHECK',report)
assert passed
runpy.run_path(str(root/'Scripts/verify_planted_stance.py'),run_name='__main__')
shutil.copy2(root/'Docs/Animation/ScaledFootwork/asset-verification.json',output/'planted-verification.json')
