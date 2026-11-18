"""수면 재질의 색상·조명 연결을 저장 없이 확인한다."""
import json
from pathlib import Path
import unreal
edit=unreal.MaterialEditingLibrary
instance=unreal.load_asset('/Game/StylizedProvencal/Materials/MI_Water_01')
material=unreal.load_asset('/Game/StylizedProvencal/Materials/MM_Water_Master')
def prop(obj,key):
 try:return str(obj.get_editor_property(key))
 except Exception:return None
rows=[]
for expression in edit.get_material_expressions(material):
 row={'name':expression.get_name(),'type':expression.get_class().get_name(),'inputs':[x.get_name() for x in edit.get_inputs_for_material_expression(material,expression) if x]}
 for key in ['parameter_name','default_value','constant','r','g','b','desc','material_function','shading_model','code','collection','parameter_id']:
  value=prop(expression,key)
  if value is not None:row[key]=value
 rows.append(row)
result={'instance':instance.get_path_name(),'parent':prop(instance,'parent'),'blend':prop(material,'blend_mode'),'shading':prop(material,'shading_model'),'nodes':rows,'outputs':{},'vectors':{},'scalars':{}}
for p in [unreal.MaterialProperty.MP_BASE_COLOR,unreal.MaterialProperty.MP_EMISSIVE_COLOR,unreal.MaterialProperty.MP_ROUGHNESS,unreal.MaterialProperty.MP_SPECULAR,unreal.MaterialProperty.MP_OPACITY]:
 node=edit.get_material_property_input_node(material,p);result['outputs'][str(p)]=node.get_name() if node else None
for name in edit.get_vector_parameter_names(instance):result['vectors'][str(name)]=str(edit.get_material_instance_vector_parameter_value(instance,name))
for name in edit.get_scalar_parameter_names(instance):result['scalars'][str(name)]=edit.get_material_instance_scalar_parameter_value(instance,name)
folder=Path('D:/Portfolio/UnrealProjects/MMO/Docs/WaterInteraction/ColorAudit');folder.mkdir(parents=True,exist_ok=True);(folder/'water-material.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8');print('WATER_COLOR_AUDIT',result['shading'],result['blend'],result['vectors'],result['outputs'])
