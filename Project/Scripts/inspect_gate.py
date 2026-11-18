import unreal
import json
from pathlib import Path

unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Levels/MainSet08_MMO')
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
rows = []
for actor in actors:
    for component in actor.get_components_by_class(unreal.StaticMeshComponent):
        mesh = component.static_mesh
        if mesh and 'gate' in mesh.get_path_name().lower():
            origin, extent = actor.get_actor_bounds(False)
            rows.append({'actor': actor.get_path_name(), 'label': actor.get_actor_label(), 'mesh': mesh.get_path_name(), 'transform': str(actor.get_actor_transform()), 'origin': [origin.x, origin.y, origin.z], 'extent': [extent.x, extent.y, extent.z], 'materials': [str(component.get_material(i).get_path_name()) for i in range(component.get_num_materials())]})
Path(unreal.Paths.project_dir(), 'Saved/GateInspection.json').write_text(json.dumps(rows, ensure_ascii=False, indent=2), encoding='utf-8')
print(json.dumps(rows, ensure_ascii=False))
actor = next(actor for actor in actors if actor.get_name() == 'StaticMeshActor_9')
mesh = actor.get_component_by_class(unreal.StaticMeshComponent).static_mesh
task = unreal.AssetExportTask()
task.object = mesh
task.filename = str(Path(unreal.Paths.project_dir(), 'Saved/GateOriginal.fbx').resolve())
task.automated = True
task.prompt = False
task.options = unreal.FbxExportOption()
assert unreal.Exporter.run_asset_export_task(task)
print('GATE_EXPORTED', mesh.get_path_name())
