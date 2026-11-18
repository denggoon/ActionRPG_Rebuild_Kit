"""저장된 원본의 의존성과 장면 연결을 함께 읽는다."""
import runpy
from pathlib import Path
folder = Path(__file__).resolve().parent
runpy.run_path(str(folder / 'audit_assets.py'), run_name='__main__')
runpy.run_path(str(folder / 'audit_scene.py'), run_name='__main__')
