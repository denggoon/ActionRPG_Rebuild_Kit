"""현재 레벨 지도 이미지·원형 미니맵 재질·입력을 생성한다."""
import runpy
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
folder='/Game/UI/Maps'
A=unreal.EditorAssetLibrary
E=unreal.MaterialEditingLibrary
A.make_directory(folder)
path=folder+'/M_Minimap'
m=unreal.load_asset(path)
if m:
    E.delete_all_material_expressions(m)
else:
    m=unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_Minimap',folder,unreal.Material,unreal.MaterialFactoryNew())
m.set_editor_property('material_domain',unreal.MaterialDomain.MD_UI)
m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT)
uv=E.create_material_expression(m,unreal.MaterialExpressionTextureCoordinate)
center=E.create_material_expression(m,unreal.MaterialExpressionVectorParameter)
center.set_editor_property('parameter_name','Center')
center.set_editor_property('default_value',unreal.LinearColor(.5,.5,0,0))
span=E.create_material_expression(m,unreal.MaterialExpressionScalarParameter)
span.set_editor_property('parameter_name','Span')
span.set_editor_property('default_value',.2)
rotation=E.create_material_expression(m,unreal.MaterialExpressionVectorParameter)
rotation.set_editor_property('parameter_name','Rotation')
rotation.set_editor_property('default_value',unreal.LinearColor(1,0,0,0))
texture=E.create_material_expression(m,unreal.MaterialExpressionTextureObjectParameter)
texture.set_editor_property('parameter_name','Map')
texture.set_editor_property('texture',unreal.load_asset('/Engine/EngineResources/WhiteSquareTexture'))
sample=E.create_material_expression(m,unreal.MaterialExpressionCustom)
sample.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT3)
sample.set_editor_property('code','float2 d=UV-.5; float2 p=Center.rg+float2(Rotation.r*d.x-Rotation.g*d.y,Rotation.g*d.x+Rotation.r*d.y)*Span; float inside=step(0,p.x)*step(0,p.y)*step(p.x,1)*step(p.y,1); return lerp(float3(.02,.04,.06),Texture2DSample(Map,MapSampler,saturate(p)).rgb,inside);')
fields=[]
for name in ['UV','Center','Span','Map','Rotation']:
    field=unreal.CustomInput();field.set_editor_property('input_name',name);fields.append(field)
sample.set_editor_property('inputs',fields)
for name,node in [('UV',uv),('Center',center),('Span',span),('Map',texture),('Rotation',rotation)]:
    assert E.connect_material_expressions(node,'',sample,name)
mask=E.create_material_expression(m,unreal.MaterialExpressionCustom)
mask.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT1)
mask.set_editor_property('code','return 1-smoothstep(.485,.5,length(UV-.5));')
field=unreal.CustomInput();field.set_editor_property('input_name','UV');mask.set_editor_property('inputs',[field])
assert E.connect_material_expressions(uv,'',mask,'UV')
assert E.connect_material_property(sample,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
assert E.connect_material_property(mask,'',unreal.MaterialProperty.MP_OPACITY)
E.recompile_material(m)
assert A.save_loaded_asset(m)
water=unreal.load_asset(folder+'/M_MapWater')
if not water:
    water=unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_MapWater',folder,unreal.Material,unreal.MaterialFactoryNew())
E.delete_all_material_expressions(water)
water.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
water.set_editor_property('used_with_spline_meshes',True)
water.set_editor_property('two_sided',True)
blue=E.create_material_expression(water,unreal.MaterialExpressionConstant3Vector)
blue.set_editor_property('constant',unreal.LinearColor(.045,.32,.47,1))
assert E.connect_material_property(blue,'',unreal.MaterialProperty.MP_BASE_COLOR)
assert E.connect_material_property(blue,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
E.recompile_material(water)
assert A.save_loaded_asset(water)
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Levels/MainSet14_MMO')
assert unreal.WorldMapEditorLibrary.bake_current_level_map()
runpy.run_path(str(root/'Scripts/create_gameplay_input_assets.py'),run_name='__main__')
print('MAP_ASSETS_SAVED')


