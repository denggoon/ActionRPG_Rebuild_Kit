"""기본 대기·착지·랜덤 대기 모션의 발 위치를 비교한다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
folder = '/Game/Characters/Seoyoon/Locomotion'
paths = [folder+'/Animations/A_Seoyoon_'+name for name in ['Idle', 'Landing', 'JumpStart', 'Run']]
paths += ['/Game/Characters/Seoyoon/IdleVariations/Animations/A_Seoyoon_'+name for name in ['DwarfIdle','DwarfIdleOne','DwarfIdleTwo','Happy','Bashful']]
report = {}
mesh = unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Source/SK_MixamoFemale')
target = unreal.load_asset('/Game/Characters/Seoyoon/SecondaryMotion/Seoyoon_SecondaryMotion/SkeletalMeshes/Seoyoon_SecondaryMotion')
pose = unreal.AnimPoseExtensions.get_reference_pose(target.skeleton)
reference = {}
for bone in ['Hips','LeftUpLeg','RightUpLeg','LeftLeg','RightLeg','LeftFoot','RightFoot','LeftToeBase','RightToeBase']:
    transform = unreal.AnimPoseExtensions.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.WORLD)
    reference[bone] = [transform.translation.x,transform.translation.y,transform.translation.z]
print('REFERENCE_STANCE',reference)
for path in paths:
    clip = unreal.load_asset(path)
    samples = []
    for i in range(13):
        time = clip.sequence_length*i/12
        pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(clip, time, unreal.AnimPoseEvaluationOptions())
        sample = {'time':time}
        for bone in ['Hips','LeftUpLeg','RightUpLeg','LeftLeg','RightLeg','LeftFoot','RightFoot','LeftToeBase','RightToeBase']:
            transform = unreal.AnimPoseExtensions.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.WORLD)
            sample[bone] = [transform.translation.x,transform.translation.y,transform.translation.z]
        samples.append(sample)
    report[clip.get_name()] = {'length':clip.sequence_length,'samples':samples}
output = root/'Docs/Animation/ScaledFootwork'
output.mkdir(parents=True,exist_ok=True)
(output/'before.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('IDLE_FOOTWORK_INSPECTION_OK')
