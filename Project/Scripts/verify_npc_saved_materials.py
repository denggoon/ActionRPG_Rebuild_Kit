import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
data=json.loads((root/'Docs/Characters/NPCAnimation/assets.json').read_text(encoding='utf-8'))
for role in ['Blacksmith','Guard','Market','Innkeeper','Child']:
 mesh=unreal.load_asset(data[role]['mesh'])
 assert mesh.materials
 for slot in mesh.materials:
  assert unreal.MaterialEditingLibrary.has_material_usage(slot.material_interface,unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH),(role,slot.material_interface)
  print('NPC_MATERIAL_DISK_OK',role,slot.material_interface.get_path_name())
print('NPC_MATERIAL_FLAGS_RELOADED_OK')
