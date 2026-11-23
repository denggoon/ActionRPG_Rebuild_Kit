"""키트의 독립 프로젝트에만 기능 시험용 지형과 연결을 생성한다."""
import json
import struct
import zlib
from pathlib import Path
import unreal

project = Path(unreal.Paths.project_dir()).resolve()
kit = project.parent
assert (kit / 'Manifest.json').is_file(), '원본 프로젝트에서는 실행할 수 없습니다.'
assert not (project / 'Content/Levels/MainSet31_MMO.umap').exists(), '원본 레벨이 있는 프로젝트에서는 중단합니다.'
light = json.loads((kit / 'Manifest.json').read_text(encoding='utf-8')).get('format') == 'MMO_REBUILD_KIT_LIGHT'
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if unreal.EditorAssetLibrary.does_asset_exist('/Game/Levels/RebuildSandbox'):
    assert level.load_level('/Game/Levels/RebuildSandbox')
    for actor in editor.get_all_level_actors():
        if actor.get_class().get_name() not in ['WorldSettings', 'Brush', 'DefaultPhysicsVolume']:
            editor.destroy_actor(actor)
else:
    assert level.new_level('/Game/Levels/RebuildSandbox')
assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
editing = unreal.MaterialEditingLibrary


def data(name, cls, folder):
    factory = unreal.DataAssetFactory()
    factory.set_editor_property('data_asset_class', cls)
    value = unreal.load_asset(folder + '/' + name)
    return value or tools.create_asset(name, folder, cls, factory)


def material(name, color, sky=False):
    folder = '/Game/Rebuild'
    value = unreal.load_asset(folder + '/' + name)
    if value:
        return value
    value = tools.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    node = editing.create_material_expression(value, unreal.MaterialExpressionVectorParameter)
    node.set_editor_property('parameter_name', 'Zenith color' if sky else 'Color')
    node.set_editor_property('default_value', unreal.LinearColor(*color, 1))
    editing.connect_material_property(node, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR if sky else unreal.MaterialProperty.MP_BASE_COLOR)
    if sky:
        value.set_editor_property('two_sided', True)
        value.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
        other = editing.create_material_expression(value, unreal.MaterialExpressionVectorParameter)
        other.set_editor_property('parameter_name', 'Horizon color')
        other.set_editor_property('default_value', unreal.LinearColor(.4,.5,.6,1))
    editing.recompile_material(value)
    assets.save_loaded_asset(value)
    return value


def occlusion_material(name, color):
    path = '/Game/Rebuild/' + name
    value = unreal.load_asset(path)
    if not value:
        # 검증된 가림 마스크를 복제하고 목업 재질의 색상만 교체한다.
        value = assets.duplicate_asset('/Game/Camera/Occlusion/M_OcclusionTest', path)
        assert value
        tint = editing.create_material_expression(value, unreal.MaterialExpressionConstant3Vector)
        tint.set_editor_property('constant', unreal.LinearColor(*color, 1))
        assert editing.connect_material_property(tint, '', unreal.MaterialProperty.MP_BASE_COLOR)
        editing.recompile_material(value)
        assert assets.save_loaded_asset(value)
    assert value.get_editor_property('blend_mode') == unreal.BlendMode.BLEND_MASKED
    return value


def mesh(label, position, scale, shape='Cube', mat=None, collision=True):
    actor = editor.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*position))
    actor.set_actor_label(label)
    component = actor.static_mesh_component
    component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/' + shape))
    actor.set_actor_scale3d(unreal.Vector(*scale))
    if mat:
        component.set_material(0, mat)
    if not collision:
        actor.set_actor_enable_collision(False)
    return actor


ground_mat = material('M_MockGround', (.16,.28,.09))
wall_mat = occlusion_material('M_MockWallOcclusion', (.25,.24,.22))
water_mat = unreal.load_asset('/Game/UI/Maps/M_MapWater') or material('M_MockWater', (.02,.25,.4))
mesh('시험 지형', (0,0,-100), (160,160,1), mat=ground_mat)
mesh('계단', (1200,0,-20), (5,4,.6), mat=wall_mat)
wall = mesh('가림 시험 벽', (800,-600,150), (.4,12,4), mat=wall_mat)
wall.tags = ['RebuildOcclusionWall']
leaves = occlusion_material('M_MockLeavesOcclusion', (.06,.2,.04))
tree = mesh('나무 가림 시험', (600,1000,350), (6,6,6), 'Sphere', leaves)
tree.tags = ['RebuildOcclusionTree']
# 하늘과 같은 엔진 구체를 나무로 등록하면 하늘까지 가림 대상으로 잡힌다.
tree_mesh = unreal.load_asset('/Game/Rebuild/SM_TreeMock')
if not tree_mesh:
    tree_mesh = assets.duplicate_asset('/Engine/BasicShapes/Sphere', '/Game/Rebuild/SM_TreeMock')
    assert assets.save_loaded_asset(tree_mesh)
tree.static_mesh_component.set_static_mesh(tree_mesh)
tree.static_mesh_component.component_tags = ['CameraSilhouetteTree']
assert unreal.TreeSilhouetteEditorLibrary.bake_tree_profile()
roof = mesh('지붕 차단 시험', (-1600,0,350), (10,10,.3), mat=wall_mat)
roof.tags = ['RebuildOcclusionRoof']
roof.static_mesh_component.component_tags = ['CameraOcclusionThinSurface']
for index, x in enumerate((-2100, -1100), 1):
    column = mesh('지붕 기둥', (x,0,100), (.5,.5,4), mat=wall_mat)
    column.tags = ['RebuildOcclusionColumn' + str(index)]
water = mesh('수면 시험', (0,1600,30), (18,14,1), 'Plane', water_mat, False)
water.tags = ['WaterSurface']
mesh('발목 깊이 시험 바닥', (-500,1300,-5), (7,5,.3), mat=ground_mat)
start = editor.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0,0,120))
start.set_actor_label('재구축 시작점')
mode = unreal.EditorAssetLibrary.load_blueprint_class('/Game/Ported/TestLevel/BP_TestLevelGameMode')
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode', mode)
for index in range(3):
    editor.spawn_actor_from_class(unreal.TrainingDummyActor, unreal.Vector(500+index*220,300,0))

scene = json.loads((kit / 'Specification/scene-contract.json').read_text(encoding='utf-8'))
unique = {}
residents = []
tod_record = None
for row in scene:
    if row['class'].endswith('.TimeOfDayController'):
        tod_record = row
    elif row.get('mesh'):
        if row['class'].endswith('.AmbientNpcActor'):
            residents.append(row)
        unique.setdefault((row['mesh'], row['properties'].get('_seated', False)), row)
for index, row in enumerate(residents if light else unique.values()):
    if light:
        position = unreal.Vector(-700 - (index % 6) * 580, 700 + (index // 6) * 650, 0)
    else:
        position = unreal.Vector(-700 - index * 260, 700, 0)
    actor = editor.spawn_actor_from_class(unreal.AmbientNpcActor, position)
    actor.set_actor_label('재구축 주민 ' + str(index+1))
    component = actor.get_component_by_class(unreal.SkeletalMeshComponent)
    component.set_skeletal_mesh_asset(unreal.load_asset(row['mesh']))
    component.set_anim_instance_class(unreal.load_class(None, row['anim_class']))
    component.set_relative_scale3d(unreal.Vector(*row['scale']))
    for key, value in row['properties'].items():
        if isinstance(value, list):
            value = [unreal.load_asset(x['asset']) for x in value]
        actor.set_editor_property(key, value)
sun = editor.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0,0,3000), unreal.Rotator(-45,0,0))
sun.light_component.set_editor_property('mobility', unreal.ComponentMobility.MOVABLE)
sun.light_component.set_editor_property('intensity', 3.0)
sky = editor.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0,0,3000))
sky.light_component.set_editor_property('mobility', unreal.ComponentMobility.MOVABLE)
sky.light_component.set_editor_property('intensity', 1.0)
sphere = mesh('시험 하늘', (0,0,0), (800,800,800), 'Sphere', material('M_MockSky', (.15,.3,.5), True), False)
fog = editor.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0,0,0))
post = editor.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0,0,0))
post.set_editor_property('unbound', True)
toon = unreal.load_asset('/Game/StylizedProvencal/Materials/MI_PP_ToonShading')
assert toon, '카툰 후처리 기능 재질이 없습니다.'
settings = post.get_editor_property('settings')
blendables = settings.get_editor_property('weighted_blendables')
entry = unreal.WeightedBlendable()
entry.set_editor_property('weight', 1.0)
entry.set_editor_property('object', toon)
blendables.set_editor_property('array', [entry])
settings.set_editor_property('weighted_blendables', blendables)
post.set_editor_property('settings', settings)
tod = editor.spawn_actor_from_class(unreal.TimeOfDayController, unreal.Vector(0,0,0))
for name, actor in [('_sun',sun),('_skyLight',sky),('_skySphere',sphere),('_fog',fog),('_postProcess',post)]:
    tod.set_editor_property(name, actor)
if tod_record:
    tod.set_editor_property('_profile', unreal.load_asset(tod_record['properties']['_profile']['asset']))
lamp = editor.spawn_actor_from_class(unreal.PointLight, unreal.Vector(-500,600,180))
lamp.light_component.set_editor_property('intensity', 1200)
tod.set_editor_property('_nightLights', [lamp])

# 현행 수면 검사와 같은 데이터 형식으로 시험 수면을 등록한다.
assert unreal.WeatherEditorLibrary.build_water_surface_data('/Game/Environment/Water/DA_RebuildSandbox')

def chunk(kind, payload):
    return struct.pack('!I',len(payload)) + kind + payload + struct.pack('!I',zlib.crc32(kind+payload)&0xffffffff)

size = 2048 if light else 256
ground_color = bytes((40, 90, 45))
map_rows = [bytearray(ground_color * size) for _ in range(size)]
if light:
    # 원형 지도에서 실제 이동 위치와 시험 시설을 함께 볼 수 있게 그린다.
    def stamp(center, half, color):
        left = int((center[1] - half[1] + 8000) * size / 16000)
        right = int((center[1] + half[1] + 8000) * size / 16000)
        top = int((8000 - center[0] - half[0]) * size / 16000)
        bottom = int((8000 - center[0] + half[0]) * size / 16000)
        fill = bytes(color) * (right - left)
        for row in map_rows[top:bottom]:
            row[left * 3:right * 3] = fill

    stamp((-650, 300), (2000, 135), (137, 124, 88))
    stamp((0, 1600), (900, 700), (48, 110, 142))
    stamp((-1600, 0), (500, 500), (143, 137, 120))
    stamp((800, -600), (50, 600), (107, 108, 106))
    stamp((600, 1000), (170, 170), (26, 60, 35))
pixels = b''.join(b'\x00' + row for row in map_rows)
png = b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('!2I5B',size,size,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(pixels))+chunk(b'IEND',b'')
image = project / 'Saved/RebuildMap.png'
image.parent.mkdir(parents=True, exist_ok=True)
image.write_bytes(png)
task = unreal.AssetImportTask()
task.filename = str(image)
task.destination_path = '/Game/Rebuild'
task.destination_name = 'T_MockMap'
task.automated = True
task.replace_existing = True
task.save = True
tools.import_asset_tasks([task])
map_data = data('DA_RebuildSandbox', unreal.load_class(None, '/Script/ActionRPG.LocalMapData'), '/Game/UI/Maps')
map_data.set_editor_property('_title', '재구축 기능 시험장')
map_data.set_editor_property('_minimum', unreal.Vector2D(-8000,-8000))
map_data.set_editor_property('_worldSize', 16000)
map_data.set_editor_property('_texture', unreal.load_asset('/Game/Rebuild/T_MockMap'))
map_data.set_editor_property('_minimapMaterial', unreal.load_asset('/Game/UI/Maps/M_Minimap'))
assets.save_loaded_asset(map_data)
assert level.save_current_level()
report = {'passed': True, 'map': '/Game/Levels/RebuildSandbox', 'npc_variants': len(unique),
          'npc_count': len(residents) if light else len(unique),
          'scope': '시험장 생성·에셋 연결. 실제 기능 통과 여부는 별도 실행 검사로 확인한다.'}
(project / 'Saved/RebuildBootstrap.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('REBUILD_BOOTSTRAP_COMPLETE')
