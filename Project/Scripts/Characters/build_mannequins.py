"""기존 기준 골격을 복사하고 단순화한 몸체를 별도 에셋으로 만든다."""
import json
from pathlib import Path

import unreal

root = Path(unreal.Paths.project_dir()).resolve()
folder = '/Game/Characters/Mannequins'
assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
editing = unreal.MaterialEditingLibrary
material = unreal.load_asset(folder + '/M_Mannequin')
regenerate = '-RegenerateMannequins' in unreal.SystemLibrary.get_command_line()
atlas_only = '-RegenerateResidentAtlas' in unreal.SystemLibrary.get_command_line()
if not material:
    material = tools.create_asset('M_Mannequin', folder, unreal.Material, unreal.MaterialFactoryNew())
if regenerate or not assets.does_asset_exist(folder + '/M_Mannequin'):
    editing.delete_all_material_expressions(material)
    color = editing.create_material_expression(material, unreal.MaterialExpressionVertexColor, -250, 0)
    rgb = editing.create_material_expression(material, unreal.MaterialExpressionComponentMask, -160, 30)
    for channel in ('r', 'g', 'b'):
        rgb.set_editor_property(channel, True)
    assert editing.connect_material_expressions(color, '', rgb, '')
    assert editing.connect_material_property(rgb, '', unreal.MaterialProperty.MP_BASE_COLOR)
    fill = editing.create_material_expression(material, unreal.MaterialExpressionMultiply, -80, 220)
    fill.set_editor_property('const_b', .16)
    assert editing.connect_material_expressions(rgb, '', fill, 'A')
    assert editing.connect_material_property(fill, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    roughness = editing.create_material_expression(material, unreal.MaterialExpressionConstant, -250, 130)
    roughness.set_editor_property('r', .77)
    editing.connect_material_property(roughness, '', unreal.MaterialProperty.MP_ROUGHNESS)
    editing.set_material_usage(material, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    editing.recompile_material(material)
    assert assets.save_loaded_asset(material, False)

records = {}
player_colors = [(0.23, 0.13, 0.25), (0.42, 0.15, 0.049)]
for index, name in enumerate(('Seoyoon', 'With_3_5', 'With_4_0', 'With_4_3', 'With_4_5')):
    path = '/Game/Characters/With/Profiles/DA_Player_' + name
    profile = unreal.load_asset(path)
    records[name] = (profile.get_editor_property('_mesh'), player_colors[bool(index)], not index)

npc_colors = {
    'Blacksmith': (.118, .110, .122), 'Guard': (.086, .154, .251), 'Market': (.42, .26, .072),
    'Innkeeper': (.100, .172, .071), 'Child': (.52, .28, .225),
}
contracts = root / 'Docs/RebuildKit'
scene_path = contracts / 'scene-contract.json'
if not scene_path.is_file():
    scene_path = root.parent / 'Specification/scene-contract.json'
scene = json.loads(scene_path.read_text(encoding='utf-8-sig'))
for row in scene:
    path = row.get('mesh')
    if path and row['class'].endswith('.AmbientNpcActor'):
        role = path.split('/')[5]
        records[role] = (unreal.load_asset(path), npc_colors[role], False)

report = {}
for name, (source, color, robe) in records.items():
    if '-MannequinSeoyoonOnly' in unreal.SystemLibrary.get_command_line() and name != 'Seoyoon':
        continue
    if atlas_only and robe:
        continue
    assert source, name
    destination = folder + '/' + source.get_name()
    if assets.does_asset_exist(destination):
        unreal.load_asset(destination)
    if not assets.does_asset_exist(destination) or regenerate or atlas_only:
        assert unreal.MannequinEditorLibrary.build_mannequin(source, destination, material, unreal.LinearColor(*color, 1), robe), name
    mesh = unreal.load_asset(destination)
    assert mesh and mesh.get_editor_property('skeleton') == source.get_editor_property('skeleton'), destination
    assert assets.save_loaded_asset(mesh, False), destination
    report[source.get_path_name().split('.')[0]] = destination

(root / 'Saved/MannequinAssets.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
if len(report) == len(records) and contracts.is_dir():
    (contracts / 'mannequin-meshes.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
print('MANNEQUIN_ASSETS_OK', len(report))
