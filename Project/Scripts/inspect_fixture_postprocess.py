"""화로에 영향을 주는 기존 후처리 그래프를 저장 없이 내보낸다."""
import unreal
import json
from pathlib import Path
root=Path(unreal.Paths.project_dir())/'Saved/BrazierReview'
for name in ('MM_PP_Sharpen','MM_PP_ToonShading'):
    material=unreal.load_asset('/Game/StylizedProvencal/Materials/'+name)
    rows=[]
    for node in unreal.ObjectIterator(unreal.MaterialExpression):
        if node.get_path_name().startswith(material.get_path_name()):
            row={'class':node.get_class().get_name(),'name':node.get_name()}
            for key in ('code','parameter_name','default_value','scene_texture_id','material_function','description'):
                try:
                    row[key]=str(node.get_editor_property(key))
                except Exception:
                    pass
            rows.append(row)
    (root/(name+'.json')).write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
    print('EXPORTED_GRAPH',name,len(rows))
