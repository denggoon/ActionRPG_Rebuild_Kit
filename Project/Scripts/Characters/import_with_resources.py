"""위드 원본을 공유 텍스처·재질과 정적 메시 4종으로만 임포트한다."""
import hashlib
import json
import shutil
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
source = Path('D:/Portfolio/UnrealProjects/MMO_Unreal/Resources/Models/chr_With')
folder = '/Game/Characters/With'
library = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
editing = unreal.MaterialEditingLibrary
before = root / 'Content/Ported/TestLevel/BP_Seoyoon.uasset'
player_hash = hashlib.sha256(before.read_bytes()).hexdigest()
unreal.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')
textures = {}
created = []
for part in ['face', 'hair', 'lo', 'up']:
    for channel in ['BaseColor', 'metallic', 'Normal', 'roughness']:
        name = 'T_With_' + part.capitalize() + '_' + channel
        path = folder + '/Textures/' + name
        texture = unreal.load_asset(path) if library.does_asset_exist(path) else None
        file = source / 'SM_Character_3_5.fbm' / (part + '_' + channel + '.png')
        if not texture:
            task = unreal.AssetImportTask()
            task.filename = str(file)
            task.destination_path = folder + '/Textures'
            task.destination_name = name
            task.automated = True
            task.replace_existing = False
            task.save = True
            tools.import_asset_tasks([task])
            texture = unreal.load_asset(path)
            created.extend(task.imported_object_paths)
        assert texture, path
        texture.set_editor_property('srgb', channel == 'BaseColor')
        if channel == 'Normal':
            texture.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP)
        elif channel in ['metallic', 'roughness']:
            texture.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_MASKS)
        assert library.save_loaded_asset(texture)
        textures[part, channel] = texture
materials = {}
for part in ['face', 'hair', 'lo', 'up']:
    name = 'M_With_' + part.capitalize()
    path = folder + '/Materials/' + name
    material = unreal.load_asset(path) if library.does_asset_exist(path) else None
    if not material:
        material = tools.create_asset(name, folder + '/Materials', unreal.Material, unreal.MaterialFactoryNew())
        for channel, output in [('BaseColor', unreal.MaterialProperty.MP_BASE_COLOR),
                                ('Normal', unreal.MaterialProperty.MP_NORMAL),
                                ('metallic', unreal.MaterialProperty.MP_METALLIC),
                                ('roughness', unreal.MaterialProperty.MP_ROUGHNESS)]:
            node = editing.create_material_expression(material, unreal.MaterialExpressionTextureSample)
            node.set_editor_property('texture', textures[part, channel])
            node.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if channel == 'Normal' else
                                     unreal.MaterialSamplerType.SAMPLERTYPE_COLOR if channel == 'BaseColor' else unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
            assert editing.connect_material_property(node, 'RGB' if channel in ['BaseColor', 'Normal'] else 'R', output)
        editing.recompile_material(material)
        assert library.save_loaded_asset(material)
        created.append(material.get_path_name())
    materials['M_' + part] = material
models = []
for suffix in ['3_5', '4_0', '4_3', '4_5']:
    name = 'SM_With_' + suffix
    path = folder + '/Meshes/' + name
    mesh = unreal.load_asset(path) if library.does_asset_exist(path) else None
    needs_import = not mesh or mesh.get_editor_property('asset_import_data').get_editor_property('import_uniform_scale') != 100
    if needs_import:
        if mesh:
            backup = root / 'Saved/WithImportBackup' / (name + '.uasset')
            backup.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(root / 'Content/Characters/With/Meshes' / (name + '.uasset'), backup)
            assert library.delete_asset(path), '이번에 가져온 위드 메시 교체 실패'
            mesh = None
        options = unreal.FbxImportUI()
        options.automated_import_should_detect_type = False
        options.import_mesh = True
        options.import_as_skeletal = False
        options.import_animations = False
        options.import_materials = False
        options.import_textures = False
        options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
        options.original_import_type = unreal.FBXImportType.FBXIT_STATIC_MESH
        options.static_mesh_import_data.combine_meshes = True
        options.static_mesh_import_data.auto_generate_collision = False
        # 원본은 미터 좌표이므로 변환 배율을 명시해 가져오기 경로 차이를 피한다.
        options.static_mesh_import_data.convert_scene_unit = False
        options.static_mesh_import_data.import_uniform_scale = 100
        options.static_mesh_import_data.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
        task = unreal.AssetImportTask()
        task.filename = str(source / ('SM_Character_' + suffix + '.fbx'))
        task.destination_path = folder + '/Meshes'
        task.destination_name = name
        task.options = options
        task.factory = unreal.FbxFactory()
        task.automated = True
        task.replace_existing = bool(mesh)
        task.replace_existing_settings = True
        task.save = True
        tools.import_asset_tasks([task])
        mesh = unreal.load_asset(path)
        created.extend(task.imported_object_paths)
    assert isinstance(mesh, unreal.StaticMesh), path
    slots = mesh.get_editor_property('static_materials')
    mapping = []
    for index, slot in enumerate(slots):
        imported = str(slot.get_editor_property('imported_material_slot_name'))
        assert imported in materials, imported
        mesh.set_material(index, materials[imported])
        mapping.append({'index': index, 'source_slot': imported, 'material': materials[imported].get_path_name()})
    assert library.save_loaded_asset(mesh)
    bounds = mesh.get_bounds()
    extent = bounds.box_extent
    assert 300 < 2*extent.z < 450, '위드 원본의 미터→cm 변환을 확인하세요.'
    models.append({'name': name, 'asset': mesh.get_path_name(), 'type': 'StaticMesh',
                   'dimensions_cm': [2*extent.x, 2*extent.y, 2*extent.z], 'slots': mapping})
assert hashlib.sha256(before.read_bytes()).hexdigest() == player_hash, '기존 플레이어가 변경됐습니다.'
report = {'completed': '원본 리소스 임포트만 완료', 'playable_integration': False, 'rigging': False,
          'unit_policy': 'FBX의 미터 단위를 언리얼 cm로 변환. 게임 내 목표 키 보정은 아직 미적용.',
          'player_blueprint_unchanged': True, 'player_sha256': player_hash,
          'models': models, 'texture_count': len(textures), 'material_count': len(materials), 'created': created}
(root / 'Docs/Characters/With/import-report.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('WITH_IMPORT_COMPLETE', len(models), len(textures), len(materials))
