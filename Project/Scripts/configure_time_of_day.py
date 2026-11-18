"""현재 메인 레벨의 TOD 연결을 검사하고 중복 없이 구성한다."""
import json
import re
from pathlib import Path
import unreal

match = re.search(r'-TODMap=([^\s]+)', unreal.SystemLibrary.get_command_line())
MAP = match.group(1) if match else '/Game/Levels/MainSet14_MMO'
OUTPUT = Path(unreal.Paths.project_saved_dir(), 'TODImplementation')
OUTPUT.mkdir(parents=True, exist_ok=True)
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.load_level(MAP)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
all_actors = actors.get_all_level_actors()
lookup = {a.get_name(): a for a in all_actors}

# 저장 전 복구용 원본을 한 번만 보관한다.
source = Path(unreal.Paths.project_content_dir(), MAP.removeprefix('/Game/') + '.umap')
backup = OUTPUT / ('Backup/' + source.name)
if not backup.exists():
    import shutil
    shutil.copy2(source, backup)

profile_name = 'DA_' + MAP.rsplit('/', 1)[-1] + '_TOD'
profile_path = '/Game/Environment/TOD/' + profile_name
profile = unreal.load_asset(profile_path)
if not profile:
    profile_class = unreal.load_class(None, '/Script/MMO.TimeOfDayProfile')
    factory = unreal.DataAssetFactory()
    factory.set_editor_property('data_asset_class', profile_class)
    profile = unreal.AssetToolsHelpers.get_asset_tools().create_asset(profile_name, '/Game/Environment/TOD', profile_class, factory)
assert profile
presentation = unreal.load_asset('/Game/Environment/TOD/M_TODPresentation')
assert presentation, '먼저 create_tod_presentation.py를 실행하세요.'
profile.set_editor_property('_presentationMaterial', presentation)
if '-TODTuneInitial' in unreal.SystemLibrary.get_command_line():
    settings = dict(profile.get_editor_property('_settings'))
    settings['NightBrightness'] = 0.65
    profile.set_editor_property('_settings', settings)

controller_class = unreal.load_class(None, '/Script/MMO.TimeOfDayController')
controllers = [a for a in all_actors if a.get_class() == controller_class]
assert len(controllers) <= 1, '중복 TOD 제어기를 먼저 정리해야 합니다.'
controller = controllers[0] if controllers else actors.spawn_actor_from_class(controller_class, unreal.Vector(0, 0, 0))
controller.set_actor_label('TOD_' + MAP.rsplit('/', 1)[-1])
controller.set_editor_property('_profile', profile)
references = {'_sun': ('LightSource', unreal.DirectionalLight), '_skyLight': ('SkyLight_1', unreal.SkyLight), '_fog': ('ExponentialHeightFog2_4', unreal.ExponentialHeightFog), '_skySphere': ('SkySphere', None), '_postProcess': ('PostProcessVolume_1', unreal.PostProcessVolume)}
for prop, (name, cls) in references.items():
    target = lookup.get(name)
    if not target:
        candidates = [a for a in all_actors if isinstance(a, cls)] if cls else [a for a in all_actors if 'BP_Sky_Sphere' in a.get_class().get_name()]
        assert len(candidates) == 1, f'{prop}: 연결 후보가 {len(candidates)}개입니다. 환경 액터를 직접 지정해야 합니다.'
        target = candidates[0]
    controller.set_editor_property(prop, target)

report = {'level': MAP, 'profile': profile_path, 'controller': controller.get_path_name(), 'sky_parameters': [], 'lamp_candidates': [], 'warnings': []}
sky = controller.get_editor_property('_skySphere')
for mesh in sky.get_components_by_class(unreal.MeshComponent):
    for material in mesh.get_materials():
        report['sky_parameters'].append({'material': material.get_path_name(), 'scalars': [str(x) for x in unreal.MaterialEditingLibrary.get_scalar_parameter_names(material)], 'vectors': [str(x) for x in unreal.MaterialEditingLibrary.get_vector_parameter_names(material)]})

# 기존 램프에 실제 광원이 있는지 조사한다. 이름만 보고 건물 전체를 점등하지 않는다.
night_lights = [a for a in controller.get_editor_property('_nightLights') if a and a.actor_has_tag('TODFixture')]
has_fixtures = bool(night_lights)
created = []
for actor in all_actors:
    name = actor.get_actor_label().lower()
    if any(token in name for token in ('lantern', 'lamp', 'torch')):
        lights = actor.get_components_by_class(unreal.LocalLightComponent)
        meshes = actor.get_components_by_class(unreal.StaticMeshComponent)
        report['lamp_candidates'].append({'name': actor.get_actor_label(), 'path': actor.get_path_name(), 'lights': len(lights), 'location': str(actor.get_actor_location()), 'bounds': str(actor.get_actor_bounds(False)), 'meshes': [m.get_editor_property('static_mesh').get_path_name() if m.get_editor_property('static_mesh') else '' for m in meshes]})
        if lights:
            night_lights.append(actor)
        elif meshes and 'street_lamp' in name and not has_fixtures:
            label = 'TOD_Lamp_' + actor.get_name()
            light_actor = next((a for a in all_actors if a.get_actor_label() == label), None)
            center, extent = actor.get_actor_bounds(False)
            position = unreal.Vector(center.x, center.y, center.z + extent.z * 0.65)
            if not light_actor:
                light_actor = actors.spawn_actor_from_class(unreal.PointLight, position)
                light_actor.set_actor_label(label)
            component = light_actor.get_component_by_class(unreal.PointLightComponent)
            component.set_mobility(unreal.ComponentMobility.MOVABLE)
            component.set_editor_property('intensity', 1800.0)
            component.set_editor_property('attenuation_radius', 650.0)
            component.set_editor_property('light_color', unreal.Color(255, 179, 91, 255))
            night_lights.append(light_actor)
            created.append(label)
night_lights = list({a.get_path_name(): a for a in night_lights}.values())
controller.set_editor_property('_nightLights', night_lights)
report['night_light_bindings'] = [a.get_actor_label() for a in night_lights]
report['prepared_lights'] = created
report['npc_positions'] = [{'label': a.get_actor_label(), 'location': str(a.get_actor_location())} for a in all_actors if isinstance(a, unreal.AmbientNpcActor)]
if not night_lights:
    report['warnings'].append('기존 랜턴에 연결 가능한 실제 광원이 없어 별도 생활 조명 배치가 필요합니다.')

unreal.EditorAssetLibrary.save_loaded_asset(profile)
assert level.save_current_level()
(OUTPUT / 'level_binding.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('TOD_LEVEL_CONFIGURED', controller.get_path_name())
