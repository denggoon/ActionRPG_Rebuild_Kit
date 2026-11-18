"""점프 클립의 다리 본 위치·회전·스케일을 확인한다."""
import unreal
import json
from pathlib import Path
root = Path(unreal.Paths.project_dir()).resolve()
library = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for actor in library.get_all_level_actors():
    if actor.get_actor_label() == 'LegContactReviewCamera':
        library.destroy_actor(actor)
report = {}
for name in ['JumpStart', 'Fall']:
    animation = unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_' + name)
    report[name] = {'length': animation.get_editor_property('sequence_length')}
    pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(animation, min(.25, report[name]['length'] * .5), unreal.AnimPoseEvaluationOptions())
    report[name]['bones'] = {bone: str(unreal.AnimPoseExtensions.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.LOCAL)) for bone in ['RightUpLeg', 'RightLeg', 'RightFoot']}
(root / 'Docs/SecondaryMotion/LegContact/animation-poses.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
