"""목·머리 보정을 옆모습으로 검증하며 기존 이동·점프 검증도 수행한다."""
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve()
script=(root/'Scripts/verify_character_locomotion.py').read_text(encoding='utf-8-sig')
script=script.replace("output = root / 'Docs/Porting/SeoyoonLocomotion'", "output = root / 'Docs/Porting/SeoyoonLocomotion/PostureSide'\noutput.mkdir(exist_ok=True)")
script=script.replace('set_camera_state_for_verification(0.6, 0, 25)','set_camera_state_for_verification(0.95, 90, 0)')
script=script.replace('unreal.Vector2D(-movement, 0)', 'unreal.Vector2D(0, movement)')
exec(compile(script,'verify_animation_posture_play.py','exec'))

