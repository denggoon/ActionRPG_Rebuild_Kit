"""위드 체형별 스켈레탈 메시와 남성 모션 원본을 별도로 임포트한다."""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve();tools=unreal.AssetToolsHelpers.get_asset_tools()
unreal.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
def import_fbx(file,folder,name,mesh=False,skeleton=None):
    old=unreal.load_asset(folder+'/'+name)
    reimport='-ReimportWithRigs' in unreal.SystemLibrary.get_command_line() and mesh and '/Import/With/' in str(file).replace('\\','/')
    if old and (not mesh or old.get_editor_property('skeleton')) and not reimport:
        return old
    options=unreal.FbxImportUI();options.automated_import_should_detect_type=False
    options.import_mesh=mesh;options.import_as_skeletal=True;options.import_animations=not mesh
    options.import_materials=False;options.import_textures=False
    options.mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH if mesh else unreal.FBXImportType.FBXIT_ANIMATION
    options.original_import_type=options.mesh_type_to_import
    if skeleton:
        options.skeleton=skeleton
    elif old and mesh:
        options.skeleton=old.get_editor_property('skeleton')
    if mesh:
        options.skeletal_mesh_import_data.set_editor_property('import_morph_targets',True)
        options.skeletal_mesh_import_data.normal_import_method=unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
    else:
        options.anim_sequence_import_data.set_editor_property('animation_length',unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
        options.anim_sequence_import_data.set_editor_property('use_default_sample_rate',True)
    task=unreal.AssetImportTask();task.filename=str(file);task.destination_path=folder;task.destination_name=name
    task.automated=True;task.save=True;task.options=options;task.factory=unreal.FbxFactory()
    print('WITH_IMPORT_OPTIONS',file,options.get_editor_property('mesh_type_to_import'),options.get_editor_property('import_mesh'),options.get_editor_property('import_as_skeletal'),options.get_editor_property('skeleton'))
    task.replace_existing=True
    tools.import_asset_tasks([task])
    result=next(a for a in task.get_objects() if isinstance(a,unreal.SkeletalMesh if mesh else unreal.AnimSequence))
    print('WITH_IMPORTED_OBJECTS',[str(a) for a in task.get_objects()])
    return result
report={'meshes':{},'male':{}}
for suffix in ['4_3','3_5','4_0','4_5']:
    folder='/Game/Characters/With/Variants/V_'+suffix+('_Final' if suffix=='3_5' else '')
    mesh=import_fbx(root/'Import/With'/f'SK_With_{suffix}.fbx',folder,'SK_With_'+suffix,True)
    materials=mesh.get_editor_property('materials')
    for index,slot in enumerate(materials):
        label=str(slot.get_editor_property('imported_material_slot_name')).lower()
        part=next(p for p in ['Face','Hair','Lo','Up'] if p.lower() in label)
        slot.set_editor_property('material_interface',unreal.load_asset('/Game/Characters/With/Materials/M_With_'+part))
        materials[index]=slot
    mesh.set_editor_property('materials',materials)
    unreal.EditorAssetLibrary.save_loaded_asset(mesh);unreal.EditorAssetLibrary.save_loaded_asset(mesh.skeleton)
    pose=unreal.AnimPoseExtensions.get_reference_pose(mesh.skeleton)
    report['meshes'][suffix]={'path':mesh.get_path_name(),'bounds':str(mesh.get_bounds()),'bones':{str(n):str(unreal.AnimPoseExtensions.get_bone_pose(pose,n,unreal.AnimPoseSpaces.WORLD)) for n in unreal.AnimPoseExtensions.get_bone_names(pose)}}
folder='/Game/Characters/With/Source/Male'
male=Path('D:/Portfolio/UnrealProjects/Animations/Male Locomotion Pack')
mesh=import_fbx(male/'Ch45_nonPBR.fbx',folder,'SK_MaleReference',True)
for name,file in [('Idle','idle'),('Walk','walking'),('Run','standard run'),('Jump','jump'),('WalkLeft','left strafe walking'),('WalkRight','right strafe walking'),('StrafeLeft','left strafe'),('StrafeRight','right strafe')]:
    animation=import_fbx(male/(file+'.fbx'),folder,'A_Male_'+name,skeleton=mesh.skeleton)
    report['male'][name]={'path':animation.get_path_name(),'duration':animation.sequence_length}
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(False,True)
(root/'Docs/Characters/With/animation-source-report.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('WITH_ANIMATION_SOURCES_OK')
