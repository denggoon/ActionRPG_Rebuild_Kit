"""분리 메시를 가져와 선택했던 성문만 거리 감지 게이트로 교체한다."""
import unreal, json
from pathlib import Path

level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level.load_level('/Game/Levels/MainSet08_MMO')
old = next(a for a in actors.get_all_level_actors() if a.get_name() == 'StaticMeshActor_9' or isinstance(a, unreal.ProximityLiftGate))
transform = old.get_actor_transform()
original = old.get_component_by_class(unreal.StaticMeshComponent)
material = original.get_material(0)
imported = []
for name in ['SM_GateFrame', 'SM_GateDoor']:
    task = unreal.AssetImportTask()
    task.filename = str(Path(unreal.Paths.project_dir(), 'SourceArt/Environment/Gates', name+'.fbx').resolve())
    task.destination_path = '/Game/Environment/Gates'
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = False
    options = unreal.FbxImportUI()
    options.import_mesh = True
    options.import_materials = False
    options.import_textures = False
    options.import_as_skeletal = False
    options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    options.static_mesh_import_data.combine_meshes = True
    options.static_mesh_import_data.auto_generate_collision = False
    options.static_mesh_import_data.import_translation = unreal.Vector()
    task.options = options
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = unreal.load_asset('/Game/Environment/Gates/'+name)
    assert mesh
    mesh.set_material(0, material)
    body = mesh.get_editor_property('body_setup')
    if name == 'SM_GateFrame':
        body.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    else:
        body.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
    unreal.EditorAssetLibrary.save_loaded_asset(mesh)
    imported.append(mesh)
gate = old if isinstance(old, unreal.ProximityLiftGate) else actors.spawn_actor_from_class(unreal.ProximityLiftGate, transform.translation, transform.rotation.rotator())
gate.set_actor_transform(transform, False, False)
gate.set_actor_label('자동 승강 성문')
gate.set_folder_path(old.get_folder_path())
gate.get_editor_property('_frame').set_static_mesh(imported[0])
gate.get_editor_property('_door').set_static_mesh(imported[1])
gate.set_editor_property('_liftHeight', 260.0)
gate.set_editor_property('_openDistance', 450.0)
gate.set_editor_property('_closeDistance', 650.0)
gate.set_editor_property('_travelTime', .85)
origin, extent = gate.get_actor_bounds(False)
assert 800 < extent.x < 1000 and 450 < extent.z < 580, (origin, extent)
if gate != old:
    actors.destroy_actor(old)
assert level.save_current_level()
print('LIFT_GATE_INSTALLED', gate.get_path_name(), origin, extent)
