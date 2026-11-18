"""카메라 순서 수정 후 기존 스타일·우클릭 입력을 확인한다."""
import unreal
import runpy
import time
from pathlib import Path

root = Path(unreal.Paths.project_dir()).resolve()
state = {'waiting': time.monotonic(), 'pie': False}

def tick(delta):
    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    pawn = unreal.GameplayStatics.get_player_character(world, 0) if world else None
    if not state['pie'] and time.monotonic() - state['waiting'] > 2:
        editor.editor_request_begin_play()
        state['pie'] = True
    if pawn:
        unreal.unregister_slate_post_tick_callback(state['handle'])
        runpy.run_path(str(root/'Scripts/verify_port_input.py'))

state['handle'] = unreal.register_slate_post_tick_callback(tick)
