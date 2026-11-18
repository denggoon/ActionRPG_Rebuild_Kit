import unreal,runpy
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
runpy.run_path(str(root/'Scripts/import_seated_npc.py'))
runpy.run_path(str(root/'Scripts/correct_resident_poses.py'))
runpy.run_path(str(root/'Scripts/verify_resident_pose_constraints.py'))
print('CHILD_UPPER_ARM_FIT_APPLIED_OK')
