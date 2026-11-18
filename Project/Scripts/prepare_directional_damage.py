"""방향 보너스 규칙을 생성하고 공격 설정과 훈련 표적에 연결한다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
folder = '/Game/Combat/Training'
path = folder + '/DA_TrainingDamageRules'
rules = unreal.load_asset(path)
if not rules:
    rules = unreal.AssetToolsHelpers.get_asset_tools().create_asset('DA_TrainingDamageRules', folder, unreal.CombatDamageRules, unreal.DataAssetFactory())
assert rules
for field, value in {'_frontHalfAngle':60.0, '_rearStartAngle':135.0, '_sideMultiplier':1.15, '_rearMultiplier':1.30, '_directBladeBonus':True, '_groundImpactBonus':False}.items():
    rules.set_editor_property(field, value)
attacks = unreal.load_asset('/Game/Characters/Seoyoon/Combat/DA_SeoyoonAttacks')
assert attacks
attacks.set_editor_property('_damageRules', rules)
unreal.EditorAssetLibrary.save_loaded_asset(rules, False)
unreal.EditorAssetLibrary.save_loaded_asset(attacks, False)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
targets = [actor for actor in actors if isinstance(actor, unreal.TrainingDummyActor)]
assert len(targets) == 3
for target in targets:
    target.get_component_by_class(unreal.CombatHealthComponent).set_editor_property('_allowDirectionalBonus', True)
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(False, True)
output = root / 'Docs/Combat/DirectionalDamage'
output.mkdir(parents=True, exist_ok=True)
(output / 'settings.json').write_text(json.dumps({'rules':rules.get_path_name(), 'front_half_angle':60, 'rear_start_angle':135, 'side_multiplier':1.15, 'rear_multiplier':1.30, 'ground_impact_bonus':False, 'targets':[target.get_path_name() for target in targets]}, ensure_ascii=False, indent=2), encoding='utf-8')
print('DIRECTIONAL_DAMAGE_ASSETS_OK')

