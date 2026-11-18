"""TOD 공통 재질을 준비한 뒤 레벨별 연결을 구성한다."""
from pathlib import Path
import unreal

scripts = Path(unreal.Paths.project_dir(), 'Scripts')
for name in ['create_tod_presentation.py', 'configure_time_of_day.py']:
    path = scripts / name
    exec(compile(path.read_text(encoding='utf-8'), str(path), 'exec'), {'__name__': '__main__'})
