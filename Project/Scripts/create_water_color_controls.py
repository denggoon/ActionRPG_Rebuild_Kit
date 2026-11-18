"""기존 수면 가장자리 마스크에 색상·조명·반사 제어를 연결한다."""
from pathlib import Path
import shutil
import unreal
root=Path('D:/Portfolio/UnrealProjects/MMO')
file=root/'Content/StylizedProvencal/Materials/MM_Water_Master.uasset'
backup=root/'Saved/WaterColorSafety/MM_Water_Master.uasset';backup.parent.mkdir(parents=True,exist_ok=True)
if not backup.exists():shutil.copy2(file,backup)
material=unreal.load_asset('/Game/StylizedProvencal/Materials/MM_Water_Master')
edit=unreal.MaterialEditingLibrary
nodes={e.get_name():e for e in edit.get_material_expressions(material)}
if 'TODFoamLighting' not in [str(n.get_editor_property('parameter_name')) for n in nodes.values() if isinstance(n,unreal.MaterialExpressionScalarParameter)]:
    foam=nodes['MaterialExpressionVectorParameter_0'];mask=nodes['MaterialExpressionSaturate_1'];base=nodes['MaterialExpressionLinearInterpolate_3']
    assert edit.get_material_property_input_node(material,unreal.MaterialProperty.MP_BASE_COLOR)==base
    assert edit.get_material_property_input_node(material,unreal.MaterialProperty.MP_EMISSIVE_COLOR) is None
    def node(cls,x,y):
        result=edit.create_material_expression(material,cls,x,y);result.set_editor_property('desc','TOD 수면 가장자리 전용 조정');return result
    def connect(a,b,pin):assert edit.connect_material_expressions(a,'',b,pin)
    lighting=node(unreal.MaterialExpressionScalarParameter,0,1800);lighting.set_editor_property('parameter_name','TODFoamLighting');lighting.set_editor_property('default_value',1)
    reflection=node(unreal.MaterialExpressionScalarParameter,0,2000);reflection.set_editor_property('parameter_name','TODFoamReflection');reflection.set_editor_property('default_value',1)
    lit=node(unreal.MaterialExpressionMultiply,300,1800);connect(foam,lit,'A');connect(lighting,lit,'B');connect(lit,base,'B')
    inverse=node(unreal.MaterialExpressionOneMinus,300,2100);connect(lighting,inverse,'')
    unlit=node(unreal.MaterialExpressionMultiply,550,2100);connect(foam,unlit,'A');connect(inverse,unlit,'B')
    emissive=node(unreal.MaterialExpressionMultiply,800,2100);connect(unlit,emissive,'A');connect(mask,emissive,'B');assert edit.connect_material_property(emissive,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    amount=node(unreal.MaterialExpressionMultiply,300,2400);connect(lighting,amount,'A');connect(reflection,amount,'B')
    blend=node(unreal.MaterialExpressionLinearInterpolate,600,2400);blend.set_editor_property('const_a',1);connect(amount,blend,'B');connect(mask,blend,'Alpha')
    for prop,y in [(unreal.MaterialProperty.MP_SPECULAR,2600),(unreal.MaterialProperty.MP_METALLIC,2800)]:
        original=edit.get_material_property_input_node(material,prop);assert original
        result=node(unreal.MaterialExpressionMultiply,900,y);connect(original,result,'A');connect(blend,result,'B');assert edit.connect_material_property(result,'',prop)
    edit.recompile_material(material)
    assert unreal.EditorAssetLibrary.save_loaded_asset(material)
print('WATER_FOAM_CONTROLS_READY')
