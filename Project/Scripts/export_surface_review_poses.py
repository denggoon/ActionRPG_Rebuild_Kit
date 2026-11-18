"""표면 검사에 사용할 현재 모션의 실제 본 변형을 읽기 전용으로 내보낸다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
result = {}
for folder in ['Locomotion/Animations', 'IdleVariations/Animations', 'Combat/Animations', 'Dodge/Animations', 'Targeting/Animations']:
    for path in unreal.EditorAssetLibrary.list_assets('/Game/Characters/Seoyoon/' + folder, recursive=True, include_folder=False):
        clip = unreal.load_asset(path)
        if not isinstance(clip, unreal.AnimSequence):
            continue
        for fraction in [0.0, 0.25, 0.5, 0.75, 1.0]:
            pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(clip, clip.sequence_length * fraction, unreal.AnimPoseEvaluationOptions())
            def encode(value):
                return {'p': list(value.translation.to_tuple()), 'q': list(value.rotation.to_tuple()), 's': list(value.scale3d.to_tuple())}
            result[clip.get_name() + ':' + str(fraction)] = {
                'path': path, 'time': clip.sequence_length * fraction,
                'bones': {str(bone): {
                    'pose': encode(unreal.AnimPoseExtensions.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.WORLD)),
                    'ref': encode(unreal.AnimPoseExtensions.get_ref_bone_pose(pose, bone, unreal.AnimPoseSpaces.WORLD))}
                    for bone in unreal.AnimPoseExtensions.get_bone_names(pose)}}
(root / 'Docs/Animation/SurfaceSeams/game-poses.json').write_text(json.dumps(result, ensure_ascii=False), encoding='utf-8')
print('SURFACE_REVIEW_POSES', len(result))
