"""날씨 재질과 Niagara 에셋을 생성한다. 런타임에는 실행하지 않는다."""
import unreal
from pathlib import Path
E = unreal.MaterialEditingLibrary
A = unreal.EditorAssetLibrary
base = '/Game/Environment/Weather/'
unreal.EditorAssetLibrary.make_directory(base)

def material(name):
    path=base+name
    if A.does_asset_exist(path):
        item=unreal.load_asset(path)
        E.delete_all_material_expressions(item)
        return item
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(name,base[:-1],unreal.Material,unreal.MaterialFactoryNew())

def node(owner,kind,**properties):
    item=E.create_material_expression(owner,kind)
    for key,value in properties.items(): item.set_editor_property(key,value)
    return item

def scalar(owner,name,value):
    return node(owner,unreal.MaterialExpressionScalarParameter,parameter_name=name,default_value=value)

def custom(owner,code,inputs,vector=False):
    item=node(owner,unreal.MaterialExpressionCustom,code=code,output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3 if vector else unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    fields=[]
    for name,source in inputs.items():
        field=unreal.CustomInput();field.set_editor_property('input_name',name);fields.append(field)
    item.set_editor_property('inputs',fields)
    for name,source in inputs.items(): assert E.connect_material_expressions(source,'RGBA' if name=='Info' else '',item,name)
    return item

def common(owner):
    return {
        'World':node(owner,unreal.MaterialExpressionWorldPosition),
        'Roof':node(owner,unreal.MaterialExpressionTextureObjectParameter,parameter_name='RoofDepth',texture=unreal.load_asset('/Engine/EngineResources/WhiteSquareTexture')),
        'Info':node(owner,unreal.MaterialExpressionVectorParameter,parameter_name='RoofInfo',default_value=unreal.LinearColor(0,0,8000,4800))
    }

m=material('M_Precipitation')
m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property('two_sided',True)
m.set_editor_property('output_translucent_velocity',True)
m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
E.set_material_usage(m,unreal.MaterialUsage.MATUSAGE_NIAGARA_SPRITES)
inputs=common(m)
inputs['UV']=node(m,unreal.MaterialExpressionTextureCoordinate)
inputs['Strength']=scalar(m,'Strength',0)
inputs['Snow']=scalar(m,'Snow',0)
inputs['Shelter']=scalar(m,'Shelter',1)
field_code=Path(unreal.Paths.project_dir(),'Shaders/WeatherFieldPosition.hlsl').read_text(encoding='utf-8')
center=node(m,unreal.MaterialExpressionParticlePositionWS)
size=scalar(m,'ParticleSize',20)
origin=node(m,unreal.MaterialExpressionVectorParameter,parameter_name='FieldOrigin',default_value=unreal.LinearColor(0,0,0,0))
elapsed=scalar(m,'FieldSeconds',0)
wind=node(m,unreal.MaterialExpressionVectorParameter,parameter_name='WindOffset',default_value=unreal.LinearColor(0,0,0,0))
previous_origin=node(m,unreal.MaterialExpressionVectorParameter,parameter_name='PreviousFieldOrigin',default_value=unreal.LinearColor(0,0,0,0))
previous_elapsed=scalar(m,'PreviousFieldSeconds',0)
previous_wind=node(m,unreal.MaterialExpressionVectorParameter,parameter_name='PreviousWindOffset',default_value=unreal.LinearColor(0,0,0,0))
inputs['Origin']=origin
rain_code=Path(unreal.Paths.project_dir(),'Shaders/RainStreakOffset.hlsl').read_text(encoding='utf-8')
view_right=node(m,unreal.MaterialExpressionVectorParameter,parameter_name='ViewRight',default_value=unreal.LinearColor(0,1,0,0))
view_up=node(m,unreal.MaterialExpressionVectorParameter,parameter_name='ViewUp',default_value=unreal.LinearColor(0,0,1,0))
rain_velocity=node(m,unreal.MaterialExpressionVectorParameter,parameter_name='RainVelocity',default_value=unreal.LinearColor(0,0,-1800,0))
previous_right=node(m,unreal.MaterialExpressionVectorParameter,parameter_name='PreviousViewRight',default_value=unreal.LinearColor(0,1,0,0))
previous_up=node(m,unreal.MaterialExpressionVectorParameter,parameter_name='PreviousViewUp',default_value=unreal.LinearColor(0,0,1,0))
previous_velocity=node(m,unreal.MaterialExpressionVectorParameter,parameter_name='PreviousRainVelocity',default_value=unreal.LinearColor(0,0,-1800,0))
vertex_code=field_code+"""
if (Snow>.5)
{
    float3 delta=World-Center;
    return fieldPosition-Center+delta*(Size/4.0-1.0);
}
"""+rain_code+"return fieldPosition-Center+rainOffset-billboardDelta;"
offset=custom(m,vertex_code,{'World':inputs['World'],'Center':center,'Origin':origin,'Elapsed':elapsed,'WindOffset':wind,'Size':size,'Snow':inputs['Snow'],'ViewRight':view_right,'ViewUp':view_up,'RainVelocity':rain_velocity},True)
previous_offset=custom(m,vertex_code,{'World':inputs['World'],'Center':center,'Origin':previous_origin,'Elapsed':previous_elapsed,'WindOffset':previous_wind,'Size':size,'Snow':inputs['Snow'],'ViewRight':previous_right,'ViewUp':previous_up,'RainVelocity':previous_velocity},True)
switch=node(m,unreal.MaterialExpressionPreviousFrameSwitch)
assert E.connect_material_expressions(offset,'',switch,'Current Frame')
assert E.connect_material_expressions(previous_offset,'',switch,'Previous Frame')
assert E.connect_material_property(switch,'',unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
opacity=custom(m, '''
float2 uvRoof = float2(World.y-Info.y, -(World.x-Info.x))/Info.a + 0.5;
float inside = step(0,uvRoof.x)*step(uvRoof.x,1)*step(0,uvRoof.y)*step(uvRoof.y,1);
float height = Info.z-Texture2DSampleLevel(Roof,RoofSampler,saturate(uvRoof),0).r;
float open = lerp(1,inside*smoothstep(height-2,height+4,World.z),Shelter);
float2 d = UV-0.5;
float flake = 1-smoothstep(0.18,0.5,length(d));
float streak = pow(saturate(1-abs(d.x)*2),1.5)*saturate(1-abs(d.y)*2);
float3 fieldDistance=abs(World-Origin.xyz)/float3(1400,1400,1500);
float edge=1-smoothstep(.7,1.0,max(fieldDistance.x,max(fieldDistance.y,fieldDistance.z)));
return lerp(streak*.9,flake*.85,Snow)*Strength*open*edge;
''',inputs)
assert E.connect_material_property(opacity,'',unreal.MaterialProperty.MP_OPACITY)
color=node(m,unreal.MaterialExpressionVectorParameter,parameter_name="ParticleColor",default_value=unreal.LinearColor(.65,.76,.88,1))
assert E.connect_material_property(color,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
E.recompile_material(m);assert A.save_loaded_asset(m)

m=material('M_WeatherSurface')
m.set_editor_property('material_domain',unreal.MaterialDomain.MD_POST_PROCESS)
inputs=common(m)
inputs['Source']=node(m,unreal.MaterialExpressionSceneTexture,scene_texture_id=unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
inputs['Normal']=node(m,unreal.MaterialExpressionSceneTexture,scene_texture_id=unreal.SceneTextureId.PPI_WORLD_NORMAL)
inputs['Depth']=node(m,unreal.MaterialExpressionSceneTexture,scene_texture_id=unreal.SceneTextureId.PPI_SCENE_DEPTH)
inputs['Stencil']=node(m,unreal.MaterialExpressionSceneTexture,scene_texture_id=unreal.SceneTextureId.PPI_CUSTOM_STENCIL)
inputs['Wetness']=scalar(m,'Wetness',0)
inputs['SnowCover']=scalar(m,'SnowCover',0)
inputs['Ripples']=scalar(m,'Ripples',0)
inputs['Time']=node(m,unreal.MaterialExpressionTime)
result=custom(m, '''
float2 uvRoof=float2(World.y-Info.y,-(World.x-Info.x))/Info.a+0.5;
float inside=step(0,uvRoof.x)*step(uvRoof.x,1)*step(0,uvRoof.y)*step(uvRoof.y,1);
float height=Info.z-Texture2DSampleLevel(Roof,RoofSampler,saturate(uvRoof),0).r;
float exposed=inside*step(height-18,World.z)*smoothstep(.35,.85,Normal.z)*step(200,Depth.r)*step(Depth.r,15000);
// 생활 조명과 캐릭터용 스텐실은 표면 날씨 보정에서 제외한다.
exposed *= (abs(Stencil.r-240)>0.5 && abs(Stencil.r-241)>0.5 && abs(Stencil.r-242)>0.5);
float grain=sin(World.x*.11)*sin(World.y*.09)*.05;
float3 wet=Source.rgb*(1-Wetness*.22*exposed);
float lum=dot(Source.rgb,float3(.2126,.7152,.0722));
float3 snow=(lum+.06)*float3(.88,.94,1.0);
float3 output=lerp(wet,snow,saturate(SnowCover*(.8+grain)*exposed));
float2 cell=floor(World.xy/36);
float random=frac(sin(dot(cell,float2(12.9898,78.233)))*43758.5453);
float cycle=frac(Time*1.4+random);
float ring=1-smoothstep(.015,.05,abs(length(frac(World.xy/36)-.5)-cycle*.45));
output+=ring*(1-cycle)*Ripples*exposed*min(lum,.3)*.35;
return output;
''',inputs,True)
assert E.connect_material_property(result,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
E.recompile_material(m);assert A.save_loaded_asset(m)
probe=material('M_WeatherFieldProbe')
probe.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
probe_inputs={}
for name in ('Center','Origin','WindOffset'):
    probe_inputs[name]=node(probe,unreal.MaterialExpressionVectorParameter,parameter_name=name,default_value=unreal.LinearColor(0,0,0,0))
probe_inputs['Elapsed']=scalar(probe,'Elapsed',0)
probe_inputs['Snow']=scalar(probe,'Snow',1)
probe_result=custom(probe,field_code+'return (fieldPosition+100000.0)/200000.0;',probe_inputs,True)
assert E.connect_material_property(probe_result,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
E.recompile_material(probe);assert A.save_loaded_asset(probe)
rain_probe=material('M_RainDirectionProbe')
rain_probe.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
rain_inputs={name:node(rain_probe,unreal.MaterialExpressionVectorParameter,parameter_name=name,default_value=unreal.LinearColor(0,0,0,0)) for name in ('World','Center','ViewRight','ViewUp','RainVelocity')}
rain_inputs['Size']=scalar(rain_probe,'Size',20)
rain_result=custom(rain_probe,rain_code+'return (rainOffset+1000.0)/2000.0;',rain_inputs,True)
assert E.connect_material_property(rain_result,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
E.recompile_material(rain_probe);assert A.save_loaded_asset(rain_probe)
for snow,name in ((False,'NS_Rain'),(True,'NS_Snow')):
    assert unreal.WeatherEditorLibrary.build_weather_system(base+name,snow),name
print('WEATHER_ASSETS_READY')

