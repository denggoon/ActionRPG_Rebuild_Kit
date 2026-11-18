import unreal
from pathlib import Path
root=Path(unreal.Paths.project_dir())
bp=unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
mesh=unreal.get_default_object(bp.generated_class()).mesh.skeletal_mesh_asset
assert unreal.WeaponGripEditorLibrary.inspect_hands(mesh,str(root/'Saved/weapon_grip_hand_vertices.json'))
print('WEAPON_GRIP_HAND_VERTICES_OK')
