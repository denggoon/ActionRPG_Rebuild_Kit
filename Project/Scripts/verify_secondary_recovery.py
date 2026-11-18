"""형태와 복원 수정 결과를 기존 물리 검사와 확대 캡처로 확인한다."""
import runpy
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
runpy.run_path(str(root / 'Scripts/verify_secondary_motion_suite.py'), init_globals={'secondary_only': True})

