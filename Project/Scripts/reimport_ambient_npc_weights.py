"""검증한 메시의 골격·애니메이션 참조를 유지하며 가중치만 다시 가져온다."""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
unreal.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
data=json.loads((root/'Docs/Characters/NPCAnimation/assets.json').read_text(encoding='utf-8'))
for role in ['Blacksmith','Guard','Market','Innkeeper']:
    mesh=unreal.load_asset(data[role]['mesh']); materials=list(mesh.materials)
    options=unreal.FbxImportUI(); options.automated_import_should_detect_type=False
    options.import_mesh=True;options.import_as_skeletal=True;options.import_animations=False;options.import_materials=False;options.import_textures=False
    options.mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH;options.original_import_type=options.mesh_type_to_import
    options.skeleton=mesh.skeleton
    options.skeletal_mesh_import_data.set_editor_property('update_skeleton_reference_pose',True)
    task=unreal.AssetImportTask();task.filename=str(root/'Import/NPCAnimation'/f'SK_{role}_Resident.fbx');task.destination_path='/Game/Characters/NPC/Ambient/'+role;task.destination_name=mesh.get_name()
    task.automated=True;task.replace_existing=True;task.save=True;task.options=options;task.factory=unreal.FbxFactory()
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]);mesh.materials=materials;unreal.EditorAssetLibrary.save_loaded_asset(mesh,False)
    for motion in ['MaleIdle' if role!='Market' else 'FemaleIdle','Waving']:
        clip=unreal.load_asset('/Game/Characters/NPC/Ambient/'+role+'/Animations/A_'+role+'_'+motion)
        unreal.GLTFExporter.export_to_gltf(clip,str(root/'Import/NPCAnimation'/f'{role}_{motion}.glb'),unreal.GLTFExportOptions(),set())
print('NPC_SMOOTH_WEIGHTS_REIMPORTED_OK')
