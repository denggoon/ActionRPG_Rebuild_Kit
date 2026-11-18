"""셀 재질 비교 시 보존해야 할 GLTF 파라미터를 기록한다."""
import json
from pathlib import Path
import unreal
report=[]
for item in json.loads(Path(unreal.Paths.project_dir(),'Docs/Porting/cel-material-bindings.json').read_text(encoding='utf-8')):
    original=unreal.load_asset(item['original'])
    if not isinstance(original,unreal.MaterialInstanceConstant):
        continue
    values={}
    for name in ['BaseColorFactor','BaseColorTexture_OffsetScale','BaseColorTexture_TilingMethod']:
        value=unreal.MaterialEditingLibrary.get_material_instance_vector_parameter_value(original,name)
        values[name]=[value.r,value.g,value.b,value.a]
    report.append({'path':item['original'],'values':values})
Path(unreal.Paths.project_dir(),'Saved/cel-source-parameters.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print(report[:3])
