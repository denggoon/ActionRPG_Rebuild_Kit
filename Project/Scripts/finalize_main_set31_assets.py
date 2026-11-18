"""새 레벨의 조명·충돌·나무 가림 자료와 지도 이미지를 마무리한다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir())
output = root / 'Docs/Porting/MainSet31'
plan = json.loads((output / 'migration-plan.json').read_text(encoding='utf-8'))
old = json.loads((output / 'current.json').read_text(encoding='utf-8'))
source = json.loads((output / 'source.json').read_text(encoding='utf-8'))
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assert level.load_level('/Game/Levels/MainSet31_MMO')
actors = list(editor.get_all_level_actors())
for actor in actors:
    if isinstance(actor, unreal.SkeletalMeshActor) and actor.get_actor_label() in {'서윤_Import2', 'Meshy_SkeletalMesh_서윤_Import0001'}:
        actor.set_editor_property('is_editor_only_actor', True)
        actor.set_actor_hidden_in_game(True)
        actor.set_actor_enable_collision(False)
definitions = {d['key']: d for d in json.loads((root / 'Docs/Environment/NightFixtures/fixtures.json').read_text(encoding='utf-8-sig'))}
for actor in actors:
    if actor.actor_has_tag('TODFixture'):
        key = next(str(t) for t in actor.tags if str(t) in definitions)
        definition = definitions[key]
        light = actor.get_component_by_class(unreal.PointLightComponent)
        light.set_editor_property('intensity_units', unreal.LightUnits.LUMENS)
        light.set_editor_property('source_radius', 4.0)
        light.set_light_color(unreal.LinearColor(*definition['color'], 1))

arch_old = next(r for r in old['actors'] if r['name'] == 'StaticMeshActor_37')
arch = next(a for a in actors if a.get_actor_label() == arch_old['label'])
mesh = arch.get_component_by_class(unreal.StaticMeshComponent).static_mesh
assert mesh.get_path_name().startswith('/Game/Backgrounds/MainSet31/'), mesh.get_path_name()
mesh.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
assert unreal.EditorAssetLibrary.save_loaded_asset(mesh)

# 재편입할 때도 화산 고정 지형의 정밀 충돌을 이어간다.
import sys
sys.path.insert(0, str(root / 'Scripts'))
from volcano_collision_policy import apply_volcano_collision_policy
apply_volcano_collision_policy(list(editor.get_all_level_actors()))

# 동일한 조명 식별자를 가진 새 텍스처만 고유화한다. 원본과 공용 에셋은 수정하지 않는다.
registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
guids, repairs = {}, []
for package in [r['package'] for r in old['files']] + list(plan['mapping'].values()):
    rows = registry.get_assets_by_package_name(package)
    if not rows or str(rows[0].asset_class_path.asset_name) != 'Texture2D':
        continue
    guid = unreal.BackgroundEditorLibrary.get_texture_lighting_guid(package)
    if guid in guids and guids[guid] != package and package.startswith('/Game/Backgrounds/MainSet31/'):
        assert unreal.BackgroundEditorLibrary.regenerate_texture_lighting_guid(package)
        updated = unreal.BackgroundEditorLibrary.get_texture_lighting_guid(package)
        repairs.append({'path': package, 'previous': guid, 'new': updated})
        guid = updated
    guids[guid] = package
assert unreal.BackgroundEditorLibrary.rebuild_current_level_texture_streaming()
unreal.BackgroundEditorLibrary.exclude_current_level_texture_from_streaming('/Engine/EngineResources/Black.Black')
assert level.save_current_level()

profile = unreal.load_asset('/Game/Camera/Occlusion/DA_TreeSilhouette')
backup = '/Game/Camera/Occlusion/DA_TreeSilhouette_BeforeMain31'
if not unreal.EditorAssetLibrary.does_asset_exist(backup):
    assert unreal.EditorAssetLibrary.duplicate_asset(profile.get_path_name(), backup)
assert unreal.TreeSilhouetteEditorLibrary.bake_tree_profile()
tree_count = unreal.TreeSilhouetteEditorLibrary.merge_tree_profile(unreal.load_asset(backup))
assert tree_count > 0
assert unreal.WorldMapEditorLibrary.bake_current_level_map()

by_name = {a.get_name(): a for a in editor.get_all_level_actors()}
preserved, differences = 0, []
for row in source['actors']:
    if row['class'].endswith('.PlayerStart'):
        continue
    actor = by_name.get(row['name'])
    if not actor or (actor.get_actor_location() - unreal.Vector(*row['location'])).length() > .01 or (actor.get_actor_scale3d() - unreal.Vector(*row['scale'])).length() > .001:
        differences.append(row['name'])
    else:
        preserved += 1
assert not differences, differences
report = {'preserved_source_placements': preserved, 'placement_differences': differences, 'texture_guid_repairs': repairs, 'tree_shapes': tree_count, 'map_image_baked': True}
(output / 'final-assets.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('MAIN31_ASSETS_FINALIZED', preserved, tree_count)
