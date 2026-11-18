"""기존 실행 경로 호환용: 화면 필터 대신 Unity 셀 재질을 생성한다."""
from pathlib import Path
import unreal
script = Path(unreal.Paths.project_dir(), "Scripts/create_unity_cel_materials.py")
exec(compile(script.read_text(encoding="utf-8-sig"), str(script), "exec"))
