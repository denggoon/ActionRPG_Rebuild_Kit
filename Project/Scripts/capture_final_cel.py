"""최종 셀 재질 화면을 검증 기록에 남긴다."""
import time
import unreal
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
player=unreal.GameplayStatics.get_player_character(world,0)
assert player
if not player.is_stylized_look_enabled():
    player.toggle_stylized_look()
assert player.get_cel_binding_count()==54
_capture_at=time.monotonic()+8
def _capture_after_streaming(delta):
    if time.monotonic()<_capture_at:
        return
    unreal.SystemLibrary.execute_console_command(world,'Shot SHOWUI filename=D:/Portfolio/UnrealProjects/MMO/Docs/Porting/TestLevel-final-cel.png')
    unreal.unregister_slate_post_tick_callback(_capture_handle)
_capture_handle=unreal.register_slate_post_tick_callback(_capture_after_streaming)
