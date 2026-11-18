"""현재 플레이 배경에서 검정 기본 텍스처를 사용하는 재질을 조사한다."""
import json
from pathlib import Path
import unreal

assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Levels/MainSet08_MMO')
editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
materials = {}
for actor in editor.get_all_level_actors():
    for component in actor.get_components_by_class(unreal.MeshComponent):
        for material in component.get_materials():
            if material:
                materials[material.get_path_name()] = material
    if isinstance(actor,unreal.LandscapeProxy):
        material = actor.get_editor_property('landscape_material')
        if material:
            materials[material.get_path_name()] = material
rows = []
for path,material in materials.items():
    textures = [str(t.get_path_name()) for t in unreal.MaterialEditingLibrary.get_material_used_textures(material)]
    if any(t.startswith('/Engine/EngineResources/Black.') for t in textures):
        row = {'material':path,'textures':textures,'class':material.get_class().get_name()}
        if isinstance(material,unreal.MaterialInstanceConstant):
            row['parent'] = str(material.get_editor_property('parent').get_path_name())
            row['parameters'] = [{'name':str(v.get_editor_property('parameter_info').get_editor_property('name')),'texture':str(v.get_editor_property('parameter_value'))} for v in material.get_editor_property('texture_parameter_values')]
        rows.append(row)
(Path(unreal.Paths.project_dir())/'Docs/Porting/MainSet08/black-materials.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
print('BLACK_MATERIALS',[(r['material'],r.get('parent')) for r in rows])
