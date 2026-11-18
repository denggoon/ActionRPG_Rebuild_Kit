"""게임 클립의 변형 행렬을 원본 기준 자세와 함께 내보낸다."""
import unreal
import json
from pathlib import Path
root = Path(unreal.Paths.project_dir()).resolve()
cases = [('idle', 'Locomotion/Animations/A_Seoyoon_Idle', .2), ('raise', 'Combat/Animations/A_Seoyoon_AirSlamRaise', .10), ('strike', 'Combat/Animations/A_Seoyoon_AirSlamStrike', .18), ('jump', 'Locomotion/Animations/A_Seoyoon_JumpStart', .28), ('fall', 'Locomotion/Animations/A_Seoyoon_Fall', .005)]
def encode(transform):
    p, q, s = transform.translation, transform.rotation, transform.scale3d
    return {'p': [p.x, p.y, p.z], 'q': [q.x, q.y, q.z, q.w], 's': [s.x, s.y, s.z]}
result = {}
for name, path, time in cases:
    clip = unreal.load_asset('/Game/Characters/Seoyoon/' + path)
    pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(clip, min(time, clip.sequence_length), unreal.AnimPoseEvaluationOptions())
    names = unreal.AnimPoseExtensions.get_bone_names(pose)
    result[name] = {str(bone): {'pose': encode(unreal.AnimPoseExtensions.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.WORLD)), 'ref': encode(unreal.AnimPoseExtensions.get_ref_bone_pose(pose, bone, unreal.AnimPoseSpaces.WORLD))} for bone in names}
(root / 'Docs/SecondaryMotion/PoseSurface/game-poses.json').write_text(json.dumps(result, ensure_ascii=False, indent=2), encoding='utf-8')
unreal.log('POSE_SKINNING_REVIEW_EXPORTED')
