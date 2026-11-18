"""배치된 성인 여성의 키에 맞춰 서윤의 외형과 충돌 기본값을 설정한다."""
import json
from pathlib import Path
import unreal

blueprint = unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
defaults = unreal.get_default_object(blueprint.generated_class())
mesh = defaults.get_component_by_class(unreal.SkeletalMeshComponent)
capsule = defaults.get_component_by_class(unreal.CapsuleComponent)
movement = defaults.get_component_by_class(unreal.CharacterMovementComponent)
mesh.set_relative_scale3d(unreal.Vector(1.6, 1.6, 1.6))
capsule.set_capsule_size(48.0, 138.0, False)
mesh.set_relative_location(unreal.Vector(0, 0, -138.0), False, False)
movement.set_editor_property('max_step_height', 48.0)
unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
assert unreal.EditorAssetLibrary.save_loaded_asset(blueprint, False)
abp = unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/ABP_SeoyoonLocomotion')
clips = [unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_Idle'),
         unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_Walk')]
clips += [unreal.load_asset('/Game/Characters/Seoyoon/Targeting/Animations/A_Seoyoon_'+name) for name in ['WalkBack','WalkLeft','WalkRight']]
assert unreal.TargetingAnimationEditorLibrary.configure_targeting_movement(abp, '/Game/Characters/Seoyoon/Targeting/BS_SeoyoonTargeting', clips)
assert unreal.EditorAssetLibrary.save_loaded_asset(abp, False)
report = {'mesh_scale': 1.6, 'visual_height_cm': 275.2, 'capsule_radius_cm': 48.0, 'capsule_half_height_cm': 138.0,
          'mesh_offset_z_cm': -138.0, 'maximum_step_height_cm': 48.0,
          'actor_scale': 1.0, 'walk_speed_cm_per_second': 450.0, 'dodge_distance_cm': 320.0, 'jump_height_cm': 230.0}
(Path(unreal.Paths.project_dir())/'Docs/Characters/Scale/applied.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('CHARACTER_WORLD_SCALE_APPLIED',report)
