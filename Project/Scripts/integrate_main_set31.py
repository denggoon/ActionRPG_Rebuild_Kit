"""새 배경 사본에 현재 MMO의 플레이·주민·환경 연결을 보존한다."""
import json
import sys
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir())
output = root / 'Docs/Porting/MainSet31'
old = json.loads((output / 'current.json').read_text(encoding='utf-8'))
old_by_name = {r['name']: r for r in old['actors']}
source = '/Game/Backgrounds/MainSet31/Main_set31'
target = '/Game/Levels/MainSet31_MMO'
library = unreal.EditorAssetLibrary
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assert not library.does_asset_exist(target), '이미 편입한 레벨을 덮어쓰지 않습니다.'
assert level.load_level(source)
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode', unreal.load_asset('/Game/Ported/TestLevel/BP_TestLevelGameMode').generated_class())
actors = list(editor.get_all_level_actors())
by_label = {a.get_actor_label(): a for a in actors}
by_name = {a.get_name(): a for a in actors}
preserved, hidden = [], []

for actor in actors:
    if isinstance(actor, unreal.LandscapeProxy):
        actor.set_editor_property('use_dynamic_material_instance', True)
    if isinstance(actor, unreal.PlayerStart):
        editor.destroy_actor(actor)
    if any(m.static_mesh and 'armored_female_3d_model' in m.static_mesh.get_name() for m in actor.get_components_by_class(unreal.StaticMeshComponent)):
        actor.set_editor_property('is_editor_only_actor', True)
        actor.set_actor_hidden_in_game(True)
        actor.set_actor_enable_collision(False)
        hidden.append(actor.get_actor_label())

start_row = next(r for r in old['actors'] if r['class'].endswith('.PlayerStart'))
start = editor.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(*start_row['location']))
start.set_actor_label('MMO_PlayerStart')
for row in old['actors']:
    if row['class'].endswith('.AmbientNpcActor'):
        actor = editor.spawn_actor_from_class(unreal.AmbientNpcActor, unreal.Vector(*row['location']))
        actor.set_actor_label(row['label'])
        transform = unreal.Transform()
        assert transform.import_text(row['relative_mesh_transform'])
        actor.set_actor_transform(transform, False, True)
        actor.tags = row['tags']
        source_name = next((t.removeprefix('Source_') for t in row['tags'] if t.startswith('Source_')), None)
        anchor = by_label.get(old_by_name[source_name]['label']) if source_name in old_by_name else None
        if anchor and not row['properties']['_seated']:
            actor.set_actor_location(anchor.get_actor_location() + unreal.Vector(*row['location']) - unreal.Vector(*old_by_name[source_name]['location']), False, True)
        if row['properties']['_seated']:
            chair_old = old_by_name['StaticMeshActor_181']
            chair = by_label.get(chair_old['label'])
            assert chair, '어린이의 기존 의자에 대응하는 배경 의자를 찾지 못했습니다.'
            actor.set_actor_location(unreal.Vector(*row['location']) + chair.get_actor_location() - unreal.Vector(*chair_old['location']), False, True)
            actor.get_editor_property('_body').set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        if anchor:
            anchor.tags = list(anchor.tags) + ['AmbientNpcSource']
            anchor.set_editor_property('is_editor_only_actor', True)
            anchor.set_actor_hidden_in_game(True)
            anchor.set_actor_enable_collision(False)
            hidden.append(anchor.get_actor_label())
        actor.set_editor_property('_seated', row['properties']['_seated'])
        actor.set_editor_property('_greetings', [unreal.load_asset(p) for p in row['properties']['_greetings']])
        mesh = actor.get_editor_property('_mesh')
        mesh.set_skeletal_mesh_asset(unreal.load_asset(row['meshes'][0]['mesh']))
        mesh.set_animation_mode(unreal.AnimationMode.ANIMATION_BLUEPRINT)
        mesh.set_anim_instance_class(unreal.load_class(None, row['animation']))
        for index, material in enumerate(row['meshes'][0]['materials']):
            if material:
                mesh.set_material(index, unreal.load_asset(material))
        preserved.append({'label': row['label'], 'kind': 'NPC', 'location': list(actor.get_actor_location().to_tuple())})
    elif row['class'].endswith('.TrainingDummyActor'):
        actor = editor.spawn_actor_from_class(unreal.TrainingDummyActor, unreal.Vector(*row['location']), unreal.Rotator(yaw=180))
        actor.set_actor_label(row['label'])
        assert actor.snap_to_ground(), row['label']
        preserved.append({'label': row['label'], 'kind': 'Training', 'location': list(actor.get_actor_location().to_tuple())})

tod_old = next(r for r in old['actors'] if r['class'].endswith('.TimeOfDayController'))
profile_path = '/Game/Environment/TOD/DA_MainSet31_MMO_TOD'
assert library.duplicate_asset(tod_old['properties']['_profile'], profile_path)
assert library.save_asset(profile_path, False)
controller = editor.spawn_actor_from_class(unreal.TimeOfDayController, unreal.Vector())
controller.set_actor_label('TOD_MainSet31_MMO')
controller.set_editor_property('_profile', unreal.load_asset(profile_path))
for name in ['_sun', '_skyLight', '_fog', '_skySphere', '_postProcess']:
    old_name = tod_old['properties'][name].split('PersistentLevel.')[1]
    actor = by_label.get(old_by_name[old_name]['label']) or by_name.get(old_name)
    assert actor, name
    controller.set_editor_property(name, actor)

# 현재 사용 중인 발광 재질을 새 배경의 같은 소품에 연결한다.
definitions = json.loads((root / 'Docs/Environment/NightFixtures/fixtures.json').read_text(encoding='utf-8-sig'))
lights, windows, house = [], [], []
for definition in definitions:
    key = definition['key']
    material = unreal.load_asset('/Game/Environment/TOD/Fixtures/MI_TODFixture_' + key)
    stencil_material = unreal.load_asset('/Game/Environment/TOD/Fixtures/MI_TODFixtureStencil_' + key)
    assert material and stencil_material
    for actor in actors:
        if actor.get_actor_location().length() < 1:
            continue
        for mesh in actor.get_components_by_class(unreal.StaticMeshComponent):
            if not mesh.static_mesh or mesh.static_mesh.get_name() != definition['mesh']:
                continue
            mesh.set_material(0, material)
            mesh.set_editor_property('render_custom_depth', False)
            stencil_actor = editor.spawn_actor_from_class(unreal.StaticMeshActor, actor.get_actor_location())
            stencil_actor.set_actor_label('TOD_Stencil_' + actor.get_name())
            stencil_actor.tags = ['TODFixtureStencil']
            stencil = stencil_actor.get_component_by_class(unreal.StaticMeshComponent)
            stencil.set_static_mesh(mesh.static_mesh)
            stencil.set_world_transform(mesh.get_world_transform(), False, False)
            stencil.set_material(0, stencil_material)
            stencil.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
            for name in ['render_in_main_pass', 'render_in_depth_pass', 'cast_shadow', 'visible_in_ray_tracing', 'affect_distance_field_lighting', 'affect_dynamic_indirect_lighting']:
                stencil.set_editor_property(name, False)
            stencil.set_editor_property('render_custom_depth', True)
            is_house = definition.get('kind') == 'window'
            stencil.set_editor_property('custom_depth_stencil_value', 242 if is_house else 241)
            (house if is_house else windows).append(mesh)
            if is_house:
                actor.tags = list(actor.tags) + ['TODHouseWindows']
            if key == 'Brazier':
                actor.tags = list(actor.tags) + ['TODBrazier']
            for index, position in enumerate(definition['light_positions_cm']):
                location = unreal.MathLibrary.transform_location(mesh.get_world_transform(), unreal.Vector(*position))
                light_actor = editor.spawn_actor_from_class(unreal.PointLight, location)
                light_actor.set_actor_label(f'TOD_Fixture_{key}_{actor.get_name()}_{index}')
                light_actor.tags = ['TODFixture', key]
                light = light_actor.get_component_by_class(unreal.PointLightComponent)
                light.set_mobility(unreal.ComponentMobility.MOVABLE)
                light.set_editor_property('intensity', definition['power'])
                light.set_editor_property('attenuation_radius', definition['radius'])
                light.set_editor_property('light_color', unreal.Color(*(round(v * 255) for v in definition['color']), 255))
                light.set_editor_property('cast_shadows', False)
                lights.append(light_actor)
controller.set_editor_property('_nightLights', lights)
controller.set_editor_property('_nightWindows', windows)
controller.set_editor_property('_houseWindows', house)
assert len([r for r in preserved if r['kind'] == 'NPC']) == 12
assert len([r for r in preserved if r['kind'] == 'Training']) == 3
assert lights and windows and house

# 재편입 때도 최종 메시 준비 후 같은 충돌 정책을 적용한다.
sys.path.insert(0, str(root / 'Scripts'))
from main31_collision_policy import apply_collision_policy
apply_collision_policy(list(editor.get_all_level_actors()))
assert unreal.EditorLoadingAndSavingUtils.save_map(world, target)
assert unreal.WeatherEditorLibrary.build_water_surface_data('/Game/Environment/Water/DA_MainSet31_MMO')
report = {'map': target, 'actor_count': len(editor.get_all_level_actors()), 'preserved': preserved, 'hidden_import_models': hidden,
          'night_lights': len(lights), 'emissive_fixtures': len(windows), 'house_windows': len(house), 'profile': profile_path}
(output / 'integration.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('MAIN31_PLAY_INTEGRATED', len(preserved), len(lights))
