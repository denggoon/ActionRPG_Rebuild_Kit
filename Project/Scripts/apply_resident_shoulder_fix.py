import runpy,unreal
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
runpy.run_path(str(root/'Scripts/reimport_ambient_npc_weights.py'))
runpy.run_path(str(root/'Scripts/correct_resident_poses.py'))
