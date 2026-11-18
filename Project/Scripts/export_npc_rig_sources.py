"""현재 NPC 외형과 원본 골격을 로컬 리깅 작업용으로 내보낸다."""
import json
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve()
output=root/'Import/NPCAnimation'; output.mkdir(parents=True,exist_ok=True)
data=json.loads((root/'Docs/Characters/Scale/inspection.json').read_text(encoding='utf-8'))
roles={'/chr_blacksmith/':'Blacksmith','/chr_guard/':'Guard','/chr_market/':'Market','/chr_innkeeper/':'Innkeeper','NeatHair':'Child'}
definitions={}
for row in data['characters']:
    for item in row['meshes']:
        for token,role in roles.items():
            if token in item['asset']:
                definitions.setdefault(role,{'mesh':item['asset'],'actors':[]})['actors'].append(row)
options=unreal.GLTFExportOptions()
for role,definition in definitions.items():
    asset=unreal.load_asset(definition['mesh'])
    assert unreal.GLTFExporter.export_to_gltf(asset,str(output/(role+'.glb')),options,set()),role
source=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Source/SK_MixamoFemale')
assert unreal.GLTFExporter.export_to_gltf(source,str(output/'MixamoReference.glb'),options,set())
(root/'Docs/Characters/NPCAnimation/sources.json').write_text(json.dumps(definitions,ensure_ascii=False,indent=2),encoding='utf-8')
print('NPC_RIG_SOURCES_EXPORTED',list(definitions))
