"""수면 반응 재질과 현재 레벨의 수면 표면 데이터를 만든다."""
import unreal
E=unreal.MaterialEditingLibrary
A=unreal.EditorAssetLibrary
base='/Game/Environment/Water/'
A.make_directory(base)
def material(name):
    path=base+name
    if A.does_asset_exist(path):
        asset=unreal.load_asset(path);E.delete_all_material_expressions(asset);return asset
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(name,base[:-1],unreal.Material,unreal.MaterialFactoryNew())
def node(owner,kind,**properties):
    item=E.create_material_expression(owner,kind)
    for k,v in properties.items():item.set_editor_property(k,v)
    return item
m=material('M_WaterImpact')
m.set_editor_property('used_with_instanced_static_meshes',True)
m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('two_sided',True)
inputs={'UV':node(m,unreal.MaterialExpressionTextureCoordinate),'Clock':node(m,unreal.MaterialExpressionScalarParameter,parameter_name='EffectTime',default_value=0),'Light':node(m,unreal.MaterialExpressionScalarParameter,parameter_name='Light',default_value=1)}
for i,name in enumerate(['Start','Life','Kind','Power']):
    raw=node(m,unreal.MaterialExpressionPerInstanceCustomData,data_index=i)
    inputs[name]=node(m,unreal.MaterialExpressionVertexInterpolator)
    assert E.connect_material_expressions(raw,'',inputs[name],'')
code='''
float age=(Clock-Start)/max(Life,.05);
float alive=step(0,age)*(1-step(1,age));
float r=length(UV-.5)*2;
float edge=1-smoothstep(.025,.075,abs(r-(.12+.82*saturate(age))));
float second=1-smoothstep(.02,.06,abs(r-(.02+.6*saturate(age-.16))));
float snow=1-step(.5,abs(Kind-1));
float contact=(1-smoothstep(.05,.35,r))*pow(1-saturate(age),3);
float action=step(1.5,Kind);
float ring=lerp(edge+second*.25*action,edge*.35+contact*.6,snow);
float large=step(2.5,Kind);
float wide=1-smoothstep(.04,.12,abs(r-(.25+.7*saturate(age))));
ring=lerp(ring,max(ring,wide*.85),large);
float sector=lerp(1,smoothstep(-.3,.25,(UV.x-.5)/max(r,.01)),step(4.5,Kind));
float foam=(1-smoothstep(.06,.2,abs(r-(.13+.68*saturate(age)))))*.3;
float broken=.55+.45*sin(atan2(UV.y-.5,UV.x-.5)*13+r*24-age*6);
return saturate((ring+foam*large*broken)*sector*pow(1-saturate(age),1.3)*alive*Power*.75)*max(.5,Light);
'''
custom=node(m,unreal.MaterialExpressionCustom,code=code,output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1)
fields=[]
for name in inputs:
    field=unreal.CustomInput();field.set_editor_property('input_name',name);fields.append(field)
custom.set_editor_property('inputs',fields)
for name,item in inputs.items():assert E.connect_material_expressions(item,'',custom,name)
color=node(m,unreal.MaterialExpressionConstant3Vector,constant=unreal.LinearColor(.62,.9,1,1))
assert E.connect_material_property(custom,'',unreal.MaterialProperty.MP_OPACITY)
assert E.connect_material_property(color,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
E.recompile_material(m);assert A.save_loaded_asset(m)
m=material('M_WaterDroplet')
m.set_editor_property('used_with_instanced_static_meshes',True)
m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED)
m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('two_sided',True)
raw={name:node(m,unreal.MaterialExpressionPerInstanceCustomData,data_index=i) for i,name in enumerate(['Start','Life','VX','VY','VZ'])}
clock=node(m,unreal.MaterialExpressionScalarParameter,parameter_name='EffectTime',default_value=0)
previous_clock=node(m,unreal.MaterialExpressionScalarParameter,parameter_name='PreviousEffectTime',default_value=0)
def custom_expr(code,inputs,vector=False):
    item=node(m,unreal.MaterialExpressionCustom,code=code,output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3 if vector else unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    fields=[]
    for name in inputs:
        field=unreal.CustomInput();field.set_editor_property('input_name',name);fields.append(field)
    item.set_editor_property('inputs',fields)
    for name,source in inputs.items():assert E.connect_material_expressions(source,'',item,name)
    return item
code='float t=clamp(Clock-Start,0,max(Life,.01)); return float3(VX*t,VY*t,VZ*t-490*t*t);'
offset=custom_expr(code,dict(raw,Clock=clock),True)
previous_offset=custom_expr(code,dict(raw,Clock=previous_clock),True)
switch=node(m,unreal.MaterialExpressionPreviousFrameSwitch)
assert E.connect_material_expressions(offset,'',switch,'Current Frame')
assert E.connect_material_expressions(previous_offset,'',switch,'Previous Frame')
assert E.connect_material_property(switch,'',unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
pixel={}
for name in ['Start','Life']:
    pixel[name]=node(m,unreal.MaterialExpressionVertexInterpolator)
    assert E.connect_material_expressions(raw[name],'',pixel[name],'')
pixel['Clock']=clock
pixel['UV']=node(m,unreal.MaterialExpressionTextureCoordinate)
mask=custom_expr('float t=Clock-Start; return step(0,t)*(1-step(Life,t))*(1-smoothstep(.25,.49,length(UV-.5)));',pixel)
assert E.connect_material_property(mask,'',unreal.MaterialProperty.MP_OPACITY_MASK)
color=node(m,unreal.MaterialExpressionConstant3Vector,constant=unreal.LinearColor(.5,.8,.9,1))
light=node(m,unreal.MaterialExpressionScalarParameter,parameter_name='Light',default_value=1)
multiply=node(m,unreal.MaterialExpressionMultiply)
assert E.connect_material_expressions(color,'',multiply,'A')
assert E.connect_material_expressions(light,'',multiply,'B')
assert E.connect_material_property(multiply,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
E.recompile_material(m);assert A.save_loaded_asset(m)
# 큰 동작의 낮은 물막은 고정 크기 풀에서 수명·불규칙한 가장자리만 재질로 갱신한다.
m=material('M_WaterSheet')
m.set_editor_property('used_with_instanced_static_meshes',True)
m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('two_sided',True)
inputs={}
for i,name in enumerate(['Start','Life','Power','Seed']):
    raw=node(m,unreal.MaterialExpressionPerInstanceCustomData,data_index=i)
    inputs[name]=node(m,unreal.MaterialExpressionVertexInterpolator)
    assert E.connect_material_expressions(raw,'',inputs[name],'')
inputs['Clock']=node(m,unreal.MaterialExpressionScalarParameter,parameter_name='EffectTime',default_value=0)
inputs['UV']=node(m,unreal.MaterialExpressionTextureCoordinate)
code="""
float t=(Clock-Start)/max(Life,.05);
float alive=step(0,t)*(1-step(1,t));
float x=abs(UV.x-.5)*2;
float y=1-UV.y;
float wave=sin(UV.x*18+Seed)*.09+sin(UV.x*39+Seed*2)*.035;
float top=(.35+.65*sin(saturate(t)*3.14159))*(1-x*x*.65)+wave;
float shape=(1-smoothstep(top-.12,top,y))*smoothstep(0,.12,y)*(1-smoothstep(.65,1,x));
float rim=1-smoothstep(.025,.09,abs(y-top+.08));
return saturate((shape*.35+rim*.7)*alive*pow(1-saturate(t),1.3)*min(Power,1.5));
"""
opacity=custom_expr(code,inputs)
assert E.connect_material_property(opacity,'',unreal.MaterialProperty.MP_OPACITY)
color=node(m,unreal.MaterialExpressionConstant3Vector,constant=unreal.LinearColor(.45,.78,.86,1))
light=node(m,unreal.MaterialExpressionScalarParameter,parameter_name='Light',default_value=1)
multiply=node(m,unreal.MaterialExpressionMultiply)
assert E.connect_material_expressions(color,'',multiply,'A')
assert E.connect_material_expressions(light,'',multiply,'B')
assert E.connect_material_property(multiply,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
E.recompile_material(m);assert A.save_loaded_asset(m)
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Levels/MainSet14_MMO')
assert unreal.WeatherEditorLibrary.build_water_surface_data(base+'DA_MainSet14_MMO')
print('WATER_ASSETS_SAVED')


