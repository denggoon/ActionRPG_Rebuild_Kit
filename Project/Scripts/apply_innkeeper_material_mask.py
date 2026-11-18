"""원본 형상을 유지한 구분 마스크와 전용 재질을 여관주인에게 적용한다."""
import unreal,json,shutil,hashlib
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve();work=root/'Import/InnkeeperTextureRepair';out=root/'Docs/Characters/NPCAnimation/HairRepair';backup=root/'Saved/InnkeeperMaterialBackup';backup.mkdir(parents=True,exist_ok=True)
edit=unreal.MaterialEditingLibrary;library=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools()
data=json.loads((root/'Docs/Characters/NPCAnimation/assets.json').read_text(encoding='utf-8'))['Innkeeper'];mesh=unreal.load_asset(data['mesh'])
materials=list(mesh.materials);original=materials[0].material_interface
if (out/'engine-material.json').exists():
    original=unreal.load_asset(json.loads((out/'engine-material.json').read_text(encoding='utf-8'))['original_material'])
def backup_asset(asset):
    relative=asset.get_path_name().split('.')[0].replace('/Game/','Content/')+'.uasset'
    path=root/relative;target=backup/path.name
    if not target.exists():shutil.copy2(path,target)
for asset in [mesh,mesh.skeleton,original]:backup_asset(asset)
if not (work/'Before.glb').exists():
    unreal.GLTFExporter.export_to_gltf(mesh,str(work/'Before.glb'),unreal.GLTFExportOptions(),set())
folder='/Game/Characters/NPC/Ambient/Innkeeper/Materials'
parent_path=folder+'/M_Innkeeper_HairRepair';instance_path=folder+'/MI_Innkeeper_HairRepair'
parent=unreal.load_asset(parent_path)
if not parent:
    assert library.duplicate_asset(original.get_editor_property('parent').get_path_name(),parent_path)
    parent=unreal.load_asset(parent_path)
    source=edit.get_material_property_input_node(parent,unreal.MaterialProperty.MP_BASE_COLOR)
    pin=edit.get_material_property_input_node_output_name(parent,unreal.MaterialProperty.MP_BASE_COLOR)
    mask=edit.create_material_expression(parent,unreal.MaterialExpressionVertexColor,-400,1400)
    correction=edit.create_material_expression(parent,unreal.MaterialExpressionCustom,100,1400)
    correction.set_editor_property('description','겹친 UV의 머리·피부 색 구분')
    correction.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    inputs=[]
    for name in ['C','Mask']:
        value=unreal.CustomInput();value.set_editor_property('input_name',name);inputs.append(value)
    correction.set_editor_property('inputs',inputs)
    correction.set_editor_property('code','''
float rg=C.r/max(C.g,0.00001);
float gb=C.g/max(C.b,0.00001);
float peach=smoothstep(1.15,1.42,rg)*smoothstep(1.1,1.4,gb)*smoothstep(0.20,0.50,C.r);
float3 hair=lerp(C,C*float3(0.22,0.29,0.36),saturate(Mask.r)*peach);
float restore=saturate(Mask.g)*(1-saturate(Mask.r))*(1-smoothstep(0.35,0.70,C.r));
return lerp(hair,float3(0.95,0.59,0.375),restore);
''')
    assert edit.connect_material_expressions(source,pin,correction,'C')
    assert edit.connect_material_expressions(mask,'',correction,'Mask')
    assert edit.connect_material_property(correction,'',unreal.MaterialProperty.MP_BASE_COLOR)
    parent.set_editor_property('used_with_skeletal_mesh',True);edit.recompile_material(parent)
    assert library.save_loaded_asset(parent,False)
if not unreal.load_asset(instance_path):assert library.duplicate_asset(original.get_path_name(),instance_path)
instance=unreal.load_asset(instance_path);edit.set_material_instance_parent(instance,parent);assert library.save_loaded_asset(instance,False)
unreal.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
options=unreal.FbxImportUI();options.automated_import_should_detect_type=False;options.import_mesh=True;options.import_as_skeletal=True;options.import_animations=False;options.import_materials=False;options.import_textures=False
options.mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH;options.original_import_type=options.mesh_type_to_import;options.skeleton=mesh.skeleton
options.skeletal_mesh_import_data.set_editor_property('update_skeleton_reference_pose',False)
options.skeletal_mesh_import_data.set_editor_property('vertex_color_import_option',unreal.VertexColorImportOption.REPLACE)
task=unreal.AssetImportTask();task.filename=str(work/'SK_Innkeeper_MaterialMask.fbx');task.destination_path='/Game/Characters/NPC/Ambient/Innkeeper';task.destination_name=mesh.get_name();task.automated=True;task.replace_existing=True;task.save=False;task.options=options;task.factory=unreal.FbxFactory()
assets.import_asset_tasks([task]);mesh=unreal.load_asset(data['mesh'])
materials[0].material_interface=instance;mesh.materials=materials;assert library.save_loaded_asset(mesh,False)
unreal.GLTFExporter.export_to_gltf(mesh,str(work/'After.glb'),unreal.GLTFExportOptions(),set())
mask_options=unreal.GLTFExportOptions();mask_options.set_editor_property('export_vertex_colors',True)
unreal.GLTFExporter.export_to_gltf(mesh,str(work/'AfterWithMask.glb'),mask_options,set())
for motion in ['MaleIdle','Waving','Acknowledging']:
    clip=unreal.load_asset('/Game/Characters/NPC/Ambient/Innkeeper/Animations/A_Innkeeper_'+motion)
    unreal.GLTFExporter.export_to_gltf(clip,str(work/('Innkeeper_'+motion+'.glb')),unreal.GLTFExportOptions(),set())
report={'mesh':mesh.get_path_name(),'original_material':original.get_path_name(),'material':instance.get_path_name(),'skeleton':mesh.skeleton.get_path_name(),'texture_parameters':[str(n) for n in edit.get_texture_parameter_names(instance)],'status':'engine_applied_pending_verification'}
(out/'engine-material.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('INNKEEPER_MATERIAL_APPLIED',json.dumps(report))
