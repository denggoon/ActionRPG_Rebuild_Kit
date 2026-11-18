"""압축된 모션을 평가해 발 고정·관절 길이·대기와 착지 연결을 확인한다."""
import json
import math
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
folder='/Game/Characters/Seoyoon/Locomotion/Animations/'
paths=[folder+'A_Seoyoon_Idle',folder+'A_Seoyoon_Landing']
paths+=['/Game/Characters/Seoyoon/IdleVariations/Animations/A_Seoyoon_'+name for name in ['DwarfIdle','DwarfIdleOne','DwarfIdleTwo','Happy','Bashful']]
options=unreal.AnimPoseEvaluationOptions()
baseline=unreal.AnimPoseExtensions.get_anim_pose_at_time(unreal.load_asset(paths[0]),0,options)
targets={bone:unreal.AnimPoseExtensions.get_bone_pose(baseline,bone,unreal.AnimPoseSpaces.WORLD).translation for bone in ['LeftFoot','RightFoot','LeftToeBase','RightToeBase']}
report=[]
for path in paths:
    clip=unreal.load_asset(path)
    drift=0
    lengths={}
    arm_angles=[]
    for frame in range(round(clip.sequence_length*60)+1):
        time=min(frame/60,clip.sequence_length)
        pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,time,options)
        for bone,target in targets.items():
            position=unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD).translation
            drift=max(drift,(position-target).length()*1.6)
        for side in ['Left','Right']:
            for a,b in [('UpLeg','Leg'),('Leg','Foot')]:
                x,y=[unreal.AnimPoseExtensions.get_bone_pose(pose,side+n,unreal.AnimPoseSpaces.WORLD).translation for n in [a,b]]
                lengths.setdefault(side+a,[]).append((x-y).length())
        arm_angles.append(unreal.AnimPoseExtensions.get_bone_pose(pose,'LeftArm',unreal.AnimPoseSpaces.LOCAL).rotation)
    length_change=max(max(values)-min(values) for values in lengths.values())
    first=arm_angles[0]
    arm_motion=max(math.degrees(2*math.acos(min(1,abs(first.x*q.x+first.y*q.y+first.z*q.z+first.w*q.w)))) for q in arm_angles)
    row={'clip':path,'foot_drift_world_cm':drift,'leg_length_change_cm':length_change,'arm_motion_degrees':arm_motion,'passed':drift<0.2 and length_change<0.01}
    if 'IdleVariations' in path:
        row['passed'] &= arm_motion>1
    report.append(row)
output={'passed':all(row['passed'] for row in report),'clips':report}
(root/'Docs/Animation/ScaledFootwork/asset-verification.json').write_text(json.dumps(output,ensure_ascii=False,indent=2),encoding='utf-8')
print('PLANTED_STANCE_CHECK',output)
assert output['passed']
