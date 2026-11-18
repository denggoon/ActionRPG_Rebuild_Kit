"""가로/세로 창에서 Unity와 동일한 세로 FOV 및 HUD 앵커를 검증한다."""
import json
import math
from pathlib import Path
import unreal
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
player=unreal.GameplayStatics.get_player_character(world,0)
assert player
controller=unreal.GameplayStatics.get_player_controller(world,0)
width,height=controller.get_viewport_size()
camera=player.get_component_by_class(unreal.CameraComponent)
horizontal=camera.get_editor_property('field_of_view')
vertical=math.degrees(2*math.atan(math.tan(math.radians(horizontal/2))/(width/height)))
hud=json.loads(player.get_hud_verification_state())
portrait=height>width
assert abs(vertical-60)<.01
assert hud['portrait']==portrait
assert abs(hud['design_width']/hud['design_height']-width/height)<.001
assert not hud['PopupLayer']
assert hud['BossPreview']==portrait
assert hud['QuestPanel/Rows']!=portrait
report={'viewport':[width,height],'horizontal_fov':horizontal,'vertical_fov':vertical,'hud':hud,'passed':True}
mode='portrait' if portrait else 'landscape'
Path(unreal.Paths.project_dir(),f'Docs/Porting/TestLevel-{mode}-verification.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
unreal.SystemLibrary.execute_console_command(world,f'Shot SHOWUI filename=D:/Portfolio/UnrealProjects/MMO/Docs/Porting/TestLevel-{mode}.png')
print(json.dumps(report,ensure_ascii=False))
