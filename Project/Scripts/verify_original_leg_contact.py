import runpy
from pathlib import Path
import unreal
runpy.run_path(str(Path(unreal.Paths.project_dir()) / 'Scripts/verify_robe_leg_contact.py'), init_globals={'leg_reference': True})
