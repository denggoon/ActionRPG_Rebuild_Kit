"""최종 저장된 머리 방향과 애니메이션 에셋을 함께 검증한다."""
import runpy
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve()
for script in ['check_animation_posture.py','check_animation_head_roll.py','check_locomotion_assets.py']:
    runpy.run_path(str(root/'Scripts'/script),run_name='__main__')

