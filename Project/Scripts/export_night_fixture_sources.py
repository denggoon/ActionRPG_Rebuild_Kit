"""등불이 합쳐진 배경 메시와 원본 텍스처를 조사용으로 내보낸다."""
import json
from pathlib import Path
import unreal

out = Path(unreal.Paths.project_saved_dir(), 'NightFixtures')
out.mkdir(exist_ok=True)
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.load_level('/Game/Levels/MainSet14_MMO')
rows = []
assets = {}
for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    for component in actor.get_components_by_class(unreal.StaticMeshComponent):
        mesh = component.get_editor_property('static_mesh')
        if not mesh:
            continue
        path = mesh.get_path_name()
        rows.append({'actor': actor.get_path_name(), 'label': actor.get_actor_label(), 'mesh': path, 'transform': str(component.get_world_transform())})
        if any(s in path.lower() for s in ('house_', 'townhouse', 'streetlamp', 'prop_fireplace')):
            assets[path] = mesh
for path, mesh in assets.items():
    task = unreal.AssetExportTask()
    task.object = mesh
    task.filename = str(out / (mesh.get_name() + '.fbx'))
    task.automated = True
    task.prompt = False
    task.replace_identical = True
    task.exporter = unreal.StaticMeshExporterFBX()
    task.options = unreal.FbxExportOption()
    task.options.set_editor_property('level_of_detail', False)
    assert unreal.Exporter.run_asset_export_task(task)
    for slot in mesh.get_editor_property('static_materials'):
        material = slot.material_interface
        if not material:
            continue
        texture = unreal.MaterialEditingLibrary.get_material_instance_texture_parameter_value(material, 'BaseColor')
        if texture:
            task = unreal.AssetExportTask()
            task.object = texture
            task.filename = str(out / (texture.get_name() + '.png'))
            task.automated = True
            task.prompt = False
            task.replace_identical = True
            task.exporter = unreal.TextureExporterPNG()
            assert unreal.Exporter.run_asset_export_task(task)
(out / 'all_meshes.json').write_text(json.dumps(rows, ensure_ascii=False, indent=2), encoding='utf-8')
print('EXPORTED_FIXTURE_SOURCES', len(assets))
