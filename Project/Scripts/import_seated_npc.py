"""기존 ABP를 유지하며 원래 치마 길이의 어린이 메시를 반영한다."""
import unreal,json,runpy
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve();path='/Game/Characters/NPC/Ambient/Child'
unreal.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
original=unreal.load_asset(path+'/SK_Child_Resident')
options=unreal.FbxImportUI();options.automated_import_should_detect_type=False;options.import_mesh=True;options.import_as_skeletal=True
options.import_animations=False;options.import_materials=False;options.import_textures=False;options.skeleton=original.skeleton
options.mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH;options.original_import_type=options.mesh_type_to_import
task=unreal.AssetImportTask();task.filename=str(root/'Import/NPCAnimation/SK_Child_Seated.fbx');task.destination_path=path;task.destination_name='SK_Child_Seated'
task.automated=True;task.replace_existing=True;task.save=True;task.options=options;task.factory=unreal.FbxFactory()
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
mesh=unreal.load_asset(path+'/SK_Child_Seated');assert mesh and mesh.skeleton==original.skeleton
mesh.materials=list(original.materials);assert unreal.EditorAssetLibrary.save_loaded_asset(mesh,False)
data=json.loads((root/'Docs/Characters/NPCAnimation/assets.json').read_text(encoding='utf-8'));data['Child']['mesh']=mesh.get_path_name()
(root/'Docs/Characters/NPCAnimation/assets.json').write_text(json.dumps(data,ensure_ascii=False,indent=2),encoding='utf-8')
unreal.EditorLoadingAndSavingUtils.load_map('/Game/Levels/MainSet14_MMO')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
child=next(actor for actor in actors if isinstance(actor,unreal.AmbientNpcActor) and actor.actor_has_tag('Child'))
child.get_editor_property('_mesh').set_skeletal_mesh_asset(mesh)
child.get_editor_property('_mesh').set_anim_instance_class(unreal.load_asset(data['Child']['blueprint']).generated_class())
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
assert unreal.EditorLoadingAndSavingUtils.save_map(world,'/Game/Levels/MainSet14_MMO')
print('SEATED_NPC_ORIGINAL_LENGTH_MESH_OK')
