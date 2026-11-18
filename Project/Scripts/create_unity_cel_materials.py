"""Unity StylizedLighting 함수와 원본 텍스처로 셀 재질 및 복원용 대응표를 만든다."""
import json
from pathlib import Path
import unreal

root = '/Game/Ported/TestLevel'
folder = root + '/StylizedLook'
edit = unreal.MaterialEditingLibrary
assets = unreal.EditorAssetLibrary
factory = unreal.AssetToolsHelpers.get_asset_tools()
source = Path('D:/Portfolio/UnityProjects/MMO_Unity6000_4_8_f1/Assets/Art/StylizedLook/Graphs/CharacterCel.shadergraph').read_text()
decoder = json.JSONDecoder()
position = 0
body = ''
while position < len(source):
    while position < len(source) and source[position].isspace():
        position += 1
    if position >= len(source):
        break
    obj, position = decoder.raw_decode(source, position)
    if obj.get('m_FunctionName') == 'StylizedLighting':
        body = obj['m_FunctionBody']
assert body
body = body.replace('float band', 'float band').replace('Result =', 'float3 Result =') + '\nreturn Result;'
master_path = folder + '/M_UnityCel'
master = unreal.load_asset(master_path) if assets.does_asset_exist(master_path) else factory.create_asset('M_UnityCel', folder, unreal.Material, unreal.MaterialFactoryNew())
edit.delete_all_material_expressions(master)
master.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
master.set_editor_property('two_sided', True)
edit.set_base_material_usage(master, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
edit.set_base_material_usage(master, unreal.MaterialUsage.MATUSAGE_NANITE)
edit.set_base_material_usage(master, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
custom = edit.create_material_expression(master, unreal.MaterialExpressionCustom, 0, 0)
custom.set_editor_property('code', body)
custom.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
inputs = ['Normal','View','LightDirection','Base','Threshold','Softness','Saturation','RimPower','RimStrength','ShadowTint','LightTint','Brightness']
custom_inputs = []
for name in inputs:
    entry = unreal.CustomInput()
    entry.set_editor_property('input_name', name)
    custom_inputs.append(entry)
custom.set_editor_property('inputs', custom_inputs)
def connect(node, name, output=''):
    assert edit.connect_material_expressions(node, output, custom, name), name
normal = edit.create_material_expression(master, unreal.MaterialExpressionVertexNormalWS, -700, 0)
view = edit.create_material_expression(master, unreal.MaterialExpressionCameraVectorWS, -700, 100)
connect(normal,'Normal')
connect(view,'View')
scalars = {'Threshold':.25, 'Softness':.055, 'Saturation':1.08, 'RimPower':3.5, 'RimStrength':.13, 'Brightness':1.18}
for name, default in scalars.items():
    node = edit.create_material_expression(master, unreal.MaterialExpressionScalarParameter, -500, len(name)*50)
    node.set_editor_property('parameter_name',name)
    node.set_editor_property('default_value',default)
    connect(node,name)
for name, default in {'LightDirection':(.48,.34,.8,0), 'ShadowTint':(.74,.78,.9,1), 'LightTint':(1,.96,.87,1)}.items():
    node = edit.create_material_expression(master, unreal.MaterialExpressionVectorParameter, -500, 200)
    node.set_editor_property('parameter_name',name)
    node.set_editor_property('default_value',unreal.LinearColor(*default))
    connect(node,name)
texture = edit.create_material_expression(master, unreal.MaterialExpressionTextureSampleParameter2D, -800, -300)
texture.set_editor_property('parameter_name','BaseMap')
texture.set_editor_property('texture',unreal.load_asset(root+'/SeoyoonNormalized/Seoyoon_Normalized/Textures/texture_0'))
if not texture.get_editor_property('texture'):
    texture.set_editor_property('texture',unreal.load_asset(root+'/Seoyoon/Seoyoon/Textures/texture_0'))
tint = edit.create_material_expression(master, unreal.MaterialExpressionVectorParameter, -800, -500)
tint.set_editor_property('parameter_name','BaseColor')
tint.set_editor_property('default_value',unreal.LinearColor(1,1,1,1))
multiply = edit.create_material_expression(master, unreal.MaterialExpressionMultiply, -400, -300)
edit.connect_material_expressions(texture,'RGB',multiply,'A')
edit.connect_material_expressions(tint,'',multiply,'B')
connect(multiply,'Base')
edit.connect_material_property(custom,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
edit.recompile_material(master)
assets.save_loaded_asset(master)
report = []
for path in assets.list_assets(root,recursive=True,include_folder=False):
    if '/StylizedLook/' in path:
        continue
    material = unreal.load_asset(path)
    if not isinstance(material, unreal.MaterialInterface):
        continue
    names = list(edit.get_texture_parameter_names(material))
    vectors = list(edit.get_vector_parameter_names(material))
    item = {'original':path, 'textures':[str(n) for n in names], 'vectors':[str(n) for n in vectors]}
    base = None
    if isinstance(material,unreal.MaterialInstanceConstant):
        for name in names:
            if any(token in str(name).lower() for token in ['basecolor','base_color','diffuse','basecolor','base color']):
                base = edit.get_material_instance_texture_parameter_value(material,name)
                if base:
                    break
        if base is None and len(names)==1:
            base=edit.get_material_instance_texture_parameter_value(material,names[0])
    elif material.get_name()=='M_SeoyoonSurface':
        base=unreal.load_asset(root+'/Seoyoon/Seoyoon/Textures/texture_0')
    if base is None:
        item['skipped']='베이스 텍스처를 판별하지 못함'
        report.append(item)
        continue
    name='MI_Cel_'+material.get_name()
    destination=folder+'/'+name
    instance=unreal.load_asset(destination) if assets.does_asset_exist(destination) else factory.create_asset(name,folder,unreal.MaterialInstanceConstant,unreal.MaterialInstanceConstantFactoryNew())
    edit.set_material_instance_parent(instance,master)
    edit.set_material_instance_texture_parameter_value(instance,'BaseMap',base)
    if isinstance(material,unreal.MaterialInstanceConstant):
        factor=edit.get_material_instance_vector_parameter_value(material,'BaseColorFactor')
        edit.set_material_instance_vector_parameter_value(instance,'BaseColor',factor)
    if '/Map/' in path:
        for parameter,value in {'Softness':.28,'Saturation':1.04,'RimStrength':.025,'Brightness':1.16}.items():
            edit.set_material_instance_scalar_parameter_value(instance,parameter,value)
        edit.set_material_instance_vector_parameter_value(instance,'ShadowTint',unreal.LinearColor(.73,.78,.88,1))
    edit.update_material_instance(instance)
    assets.save_loaded_asset(instance)
    item.update(stylized=instance.get_path_name(),base=base.get_path_name())
    report.append(item)
Path(unreal.Paths.project_dir(),'Docs/Porting/cel-material-bindings.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('셀 재질 생성 완료:',len([r for r in report if 'stylized' in r]),'개')
