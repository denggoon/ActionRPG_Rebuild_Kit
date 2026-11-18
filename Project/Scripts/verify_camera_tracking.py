"""프레임률 변화에 따른 캐릭터와 카메라의 수평 추적 차이를 측정한다."""
import unreal
import time
import json
from pathlib import Path

root = Path(unreal.Paths.project_dir()).resolve()
output = root / 'Docs/Camera'
output.mkdir(parents=True, exist_ok=True)
state = {'waiting': time.monotonic(), 'events': set(), 't': 0.0, 'samples': []}

def tick(delta):
    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    pawn = unreal.GameplayStatics.get_player_character(world, 0) if world else None
    if not pawn:
        if 'pie' not in state['events'] and time.monotonic() - state['waiting'] > 2:
            editor.editor_request_begin_play()
            state['events'].add('pie')
        return
    if 'prepared' not in state['events']:
        if pawn.get_editor_property('character_movement').is_falling():
            return
        state['events'].add('prepared')
        state['origin'] = pawn.get_actor_location()
        state['fps'] = unreal.SystemLibrary.get_console_variable_int_value('t.MaxFPS')
        pawn.set_camera_state_for_verification(.2, 90, 25)
    state['t'] += delta
    t = state['t']
    phase = min(3, int(t / 3))
    if state.get('phase') != phase:
        state['phase'] = phase
        pawn.set_virtual_movement_input(unreal.Vector2D())
        pawn.set_actor_location(state['origin'], False, True)
        state['baseline'] = None
    local_t = t - phase * 3
    fps = [30, 60, 120, 30 if int(local_t / .2) % 2 == 0 else 90][phase]
    unreal.SystemLibrary.execute_console_command(world, 't.MaxFPS ' + str(fps))
    pawn.set_virtual_movement_input(unreal.Vector2D(0, 1) if .7 < local_t < 2.5 else unreal.Vector2D())
    pos = pawn.get_actor_location()
    camera = unreal.GameplayStatics.get_player_camera_manager(world, 0).get_camera_location()
    offset = [camera.x - pos.x, camera.y - pos.y]
    if .3 < local_t < .6:
        state['baseline'] = offset
    if local_t > 1.1 and local_t < 2.4 and pawn.get_velocity().length() > 100 and state['baseline']:
        error = ((offset[0] - state['baseline'][0])**2 + (offset[1] - state['baseline'][1])**2)**.5
        state['samples'].append({'phase': phase, 'fps_limit': fps, 'delta': delta, 'error_cm': error})
    if t > 12:
        unreal.unregister_slate_post_tick_callback(state['handle'])
        pawn.set_virtual_movement_input(unreal.Vector2D())
        unreal.SystemLibrary.execute_console_command(world, 't.MaxFPS ' + str(state['fps']))
        editor.editor_request_end_play()
        checks = {str(phase): {'samples': len([x for x in state['samples'] if x['phase'] == phase]), 'max_error_cm': max((x['error_cm'] for x in state['samples'] if x['phase'] == phase), default=-1)} for phase in range(4)}
        filename = 'tracking-after.json' if (output/'tracking-before.json').exists() else 'tracking-before.json'
        (output/filename).write_text(json.dumps({'checks': checks, 'samples': state['samples']}, ensure_ascii=False, indent=2), encoding='utf-8')
        unreal.log('CAMERA_TRACKING_CHECK ' + str(checks))

state['handle'] = unreal.register_slate_post_tick_callback(tick)
