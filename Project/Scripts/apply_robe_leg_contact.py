"""다리 접촉을 보강한 물리 자산을 구성하고 실제 동작을 캡처한다."""
import runpy
from pathlib import Path
import unreal
root = Path(unreal.Paths.project_dir()).resolve()
runpy.run_path(str(root / 'Scripts/finalize_secondary_motion.py'))
runpy.run_path(str(root / 'Scripts/verify_secondary_motion.py'))
