"""제공 FBX의 기준 골격과 모션을 함께 가져와 원본 자세를 보존한다."""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve();folder='/Game/Characters/NPC/Ambient/SourceExactV2'
unreal.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
report={}
for name,file in [('MaleIdle','Male Standard Idle'),('FemaleIdle','Female Standing Idle'),('Sitting','Sitting'),('Waving','Waving'),('Acknowledging','Acknowledging')]:
    path=folder+'/'+name
    mesh=unreal.load_asset(path+'/SK_'+name)
    if not mesh:
        options=unreal.FbxImportUI();options.automated_import_should_detect_type=False;options.import_mesh=True;options.import_as_skeletal=True;options.import_animations=True
        options.anim_sequence_import_data.set_editor_property('snap_to_closest_frame_boundary',True);options.anim_sequence_import_data.set_editor_property('use_default_sample_rate',True)
        options.import_materials=False;options.import_textures=False;options.mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH;options.original_import_type=options.mesh_type_to_import
        task=unreal.AssetImportTask();task.filename=str(root.parent/'Animations'/(file+'.fbx'));task.destination_path=path;task.destination_name='SK_'+name;task.options=options;task.factory=unreal.FbxFactory();task.automated=True;task.replace_existing=True;task.save=True
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]);mesh=unreal.load_asset(path+'/SK_'+name)
    clips=[unreal.load_asset(p) for p in unreal.EditorAssetLibrary.list_assets(path,True,False)]
    clip=next(asset for asset in clips if isinstance(asset,unreal.AnimSequence) and 'mixamo_com' in asset.get_name())
    for asset in clips:
        if asset: assert unreal.EditorAssetLibrary.save_loaded_asset(asset,False)
    pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,.1,unreal.AnimPoseEvaluationOptions())
    bones={bone:list(unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD).translation.to_tuple()) for bone in ['Hips','Head','LeftArm','LeftForeArm','LeftHand','RightArm','RightForeArm','RightHand']}
    report[name]={'mesh':mesh.get_path_name(),'clip':clip.get_path_name(),'length':clip.sequence_length,'bones':bones}
(root/'Docs/Characters/NPCAnimation/exact-sources.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('EXACT_NPC_SOURCES_IMPORTED_OK')

