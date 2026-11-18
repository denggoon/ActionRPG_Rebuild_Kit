"""팔 방향의 대칭과 기존 접지·상체 정렬을 실제 모션으로 확인한다."""
import json
import math
import runpy
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
clip=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_Idle')
options=unreal.AnimPoseEvaluationOptions()
maximum_angle=0
maximum_hand_difference=0
for frame in range(round(clip.sequence_length*60)+1):
    pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,min(frame/60,clip.sequence_length),options)
    def position(bone):
        return unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD).translation
    for first,second in [('Arm','ForeArm'),('ForeArm','Hand')]:
        left=position('Left'+second)-position('Left'+first)
        right=position('Right'+second)-position('Right'+first)
        mirror=unreal.Vector(-right.x,right.y,right.z)
        dot=(left.x*mirror.x+left.y*mirror.y+left.z*mirror.z)/(left.length()*mirror.length())
        maximum_angle=max(maximum_angle,math.degrees(math.acos(max(-1,min(1,dot)))))
    left=position('LeftHand')-position('LeftArm')
    right=position('RightHand')-position('RightArm')
    maximum_hand_difference=max(maximum_hand_difference,(left-unreal.Vector(-right.x,right.y,right.z)).length()*1.6)
report={'passed':maximum_angle<1 and maximum_hand_difference<4,'maximum_arm_direction_difference_degrees':maximum_angle,'maximum_hand_offset_difference_cm':maximum_hand_difference}
(root/'Docs/Animation/IdleRecovery/arm-verification.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('IDLE_ARM_SYMMETRY',report)
assert report['passed']
runpy.run_path(str(root/'Scripts/verify_upright_idle.py'),run_name='__main__')
