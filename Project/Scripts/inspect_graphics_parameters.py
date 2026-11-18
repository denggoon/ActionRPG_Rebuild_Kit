"""공통 그래픽 옵션에 필요한 기존 재질 매개변수를 읽기만 한다."""
import json
from pathlib import Path
import unreal

edit = unreal.MaterialEditingLibrary
paths = [
    '/Game/StylizedProvencal/Materials/MI_PP_ToonShading',
    '/Game/Ported/MainSet/StylizedLook/MI_MainSet_Zelda_Toon',
    '/Game/Ported/MainSet/StylizedLook/MI_MainSet_Mabinogi_Toon',
    '/Game/Ported/MainSet/StylizedLook/MI_MainSet_TreeOfSavior_Toon',
    '/Game/Ported/TestLevel/StylizedLook/MI_Cel_M_SeoyoonSurface',
    '/Game/Ported/TestLevel/StylizedLook/MI_Mabinogi_Cel_M_SeoyoonSurface',
    '/Game/Ported/TestLevel/StylizedLook/MI_TreeOfSavior_Cel_M_SeoyoonSurface',
]
result = {}
for path in paths:
    material = unreal.load_asset(path)
    if not material:
        continue
    values = {'scalars': {}, 'vectors': {}}
    for name in edit.get_scalar_parameter_names(material):
        values['scalars'][str(name)] = edit.get_material_instance_scalar_parameter_value(material, name)
    for name in edit.get_vector_parameter_names(material):
        color = edit.get_material_instance_vector_parameter_value(material, name)
        values['vectors'][str(name)] = [color.r, color.g, color.b, color.a]
    values['parent'] = material.get_editor_property('parent').get_path_name()
    result[path] = values
output = Path(unreal.Paths.project_dir()) / 'Saved/GraphicsParameterAudit.json'
output.write_text(json.dumps(result, ensure_ascii=False, indent=2), encoding='utf-8')
