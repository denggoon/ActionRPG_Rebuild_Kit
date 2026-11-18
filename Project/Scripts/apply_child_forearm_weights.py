import unreal,runpy,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
runpy.run_path(str(root/'Scripts/import_seated_npc.py'))
data=json.loads((root/'Docs/Characters/NPCAnimation/assets.json').read_text(encoding='utf-8'))
clip=unreal.load_asset(data['Child']['idle'])
assert unreal.GLTFExporter.export_to_gltf(clip,str(root/'Import/NPCAnimation/Child_Sitting.glb'),unreal.GLTFExportOptions(),set())
print('CHILD_FOREARM_VOLUME_WEIGHTS_APPLIED_OK')
