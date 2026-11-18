"""어린이의 앉는 면 접촉을 정면·측면에서 확인한다."""
from pathlib import Path
import unreal
script=Path(unreal.Paths.project_dir())/'Scripts/capture_ambient_npcs.py'
exec(script.read_text(encoding='utf-8').replace("cases += [('Child','idle',1.4,'side')]", "cases = [('Child','idle',.8,'front'),('Child','idle',1.4,'side')]"))
