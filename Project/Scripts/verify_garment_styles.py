"""플레이에서 네 스타일의 의상 접촉과 재질 순환을 확인한다."""
import unreal
import time
import json
from pathlib import Path
root = Path(unreal.Paths.project_dir()).resolve()
output = root / 'Docs/SecondaryMotion/PoseSurface/Styles'
output.mkdir(parents=True, exist_ok=True)
state = {'waiting': time.monotonic(), 'styles': [], 'events': set()}

def tick(delta):
    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    pawn = unreal.GameplayStatics.get_player_character(world, 0) if world else None
    if not pawn:
        if 'pie' not in state['events'] and time.monotonic() - state['waiting'] > 2:
            state['events'].add('pie')
            editor.editor_request_begin_play()
        return
    if 'start' not in state:
        state['start'] = unreal.GameplayStatics.get_time_seconds(world)
        pawn.set_camera_state_for_verification(.86, 165, 16)
    t = unreal.GameplayStatics.get_time_seconds(world) - state['start']
    for at, name in [(2, 'original'), (4, 'zelda'), (6, 'mabinogi'), (8, 'tos')]:
        if t > at and name not in state['events']:
            state['events'].add(name)
            if name != 'original':
                pawn.toggle_stylized_look()
            state['styles'].append({'name': name, 'style': str(pawn.get_look_style()), 'material': pawn.mesh.get_material(0).get_path_name()})
        key = 'shot-' + name
        if t > at + .8 and key not in state['events']:
            state['events'].add(key)
            unreal.SystemLibrary.execute_console_command(world, 'HighResShot 1000x1000 filename=' + (output / (name + '.png')).as_posix())
    if t > 10:
        unreal.unregister_slate_post_tick_callback(state['handle'])
        assert len({row['material'] for row in state['styles']}) == 4
        assert unreal.SystemLibrary.get_console_variable_int_value('r.LumenScene.Radiosity.HardwareRayTracing') == 0
        (output / 'verification.json').write_text(json.dumps({'passed': True, 'styles': state['styles']}, ensure_ascii=False, indent=2), encoding='utf-8')
        editor.editor_request_end_play()
        unreal.log('GARMENT_STYLE_VERIFICATION_COMPLETE')

state['handle'] = unreal.register_slate_post_tick_callback(tick)
