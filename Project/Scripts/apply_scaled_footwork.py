"""양발 대기 기준을 통일하고 커진 체격에 맞는 이동 값을 저장한다."""
import json
import shutil
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
backup = root/'Saved/ScaledFootworkBackup'
backup.mkdir(parents=True,exist_ok=True)
paths = ['/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_'+name for name in ['Idle','Landing']]
paths += ['/Game/Characters/Seoyoon/IdleVariations/Animations/A_Seoyoon_'+name for name in ['DwarfIdle','DwarfIdleOne','DwarfIdleTwo','Happy','Bashful']]
blueprint_path = '/Game/Ported/TestLevel/BP_Seoyoon'
abp_path = '/Game/Characters/Seoyoon/Locomotion/ABP_SeoyoonLocomotion'
for path in paths+[blueprint_path, abp_path]:
    source = root/'Content'/ (path.removeprefix('/Game/')+'.uasset')
    destination = backup/source.relative_to(root/'Content')
    destination.parent.mkdir(parents=True,exist_ok=True)
    if not destination.exists():
        shutil.copy2(source,destination)
for path in paths:
    clip = unreal.load_asset(path)
    assert unreal.LocomotionAnimationEditorLibrary.bake_planted_stance(clip,path.endswith('_Landing')), path
    assert unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
abp = unreal.load_asset(abp_path)
assert unreal.LocomotionAnimationEditorLibrary.use_stride_speed(abp)
assert unreal.EditorAssetLibrary.save_loaded_asset(abp,False)
bp = unreal.load_asset(blueprint_path)
defaults = unreal.get_default_object(bp.generated_class())
defaults.set_editor_property('_walkSpeed',720)
movement = defaults.get_component_by_class(unreal.CharacterMovementComponent)
movement.set_editor_property('max_walk_speed',720)
movement.set_editor_property('max_acceleration',3276.8)
movement.set_editor_property('braking_deceleration_walking',3276.8)
movement.set_editor_property('gravity_scale',1.6)
movement.set_editor_property('jump_z_velocity',(2*980*1.6*368)**0.5)
dodge = defaults.get_component_by_class(unreal.CharacterDodgeComponent)
dodge.set_editor_property('_distance',512)
dodge.set_editor_property('_quickStepDistance',288)
targeting = defaults.get_component_by_class(unreal.CharacterTargetingComponent)
settings = targeting.get_editor_property('_settings')
source = root/'Content'/(settings.get_path_name().split('.')[0].removeprefix('/Game/')+'.uasset')
destination = backup/source.relative_to(root/'Content')
destination.parent.mkdir(parents=True,exist_ok=True)
if not destination.exists():
    shutil.copy2(source,destination)
settings.set_editor_property('_movementSpeed',288)
settings.set_editor_property('_acquireDistance',1920)
settings.set_editor_property('_releaseDistance',2400)
assert unreal.EditorAssetLibrary.save_loaded_asset(settings,False)
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
assert unreal.EditorAssetLibrary.save_loaded_asset(bp,False)
report={'scale':1.6,'walk_speed':720,'run_speed':864,'targeting_speed':288,'roll_distance':512,'quickstep_distance':288,'first_jump_height':368,'second_jump_height':240,'gravity_scale':1.6,'clips':paths,'targeting_settings':settings.get_path_name()}
(root/'Docs/Animation/ScaledFootwork/applied.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('SCALED_FOOTWORK_APPLIED_OK')
