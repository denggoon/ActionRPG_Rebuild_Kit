"""발광색 유지용 후처리와 생활 조명 연결을 순서대로 구성한다."""
import runpy
from pathlib import Path
import unreal

scripts = Path(unreal.Paths.project_dir(),'Scripts')
runpy.run_path(str(scripts/'create_tod_presentation.py'))
runpy.run_path(str(scripts/'configure_night_fixtures.py'))
