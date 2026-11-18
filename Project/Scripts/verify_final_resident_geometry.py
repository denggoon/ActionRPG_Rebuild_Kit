from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO')
for name in ['verify_resident_mesh_deformation.py','verify_child_arm_volume.py','verify_resident_source_geometry.py']:
 exec(compile((root/'Scripts'/name).read_text(encoding='utf-8'),name,'exec'))
