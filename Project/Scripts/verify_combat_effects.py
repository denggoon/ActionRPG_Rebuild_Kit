"""공격 입력으로 궤적·착지 충격·정리와 반복 사용을 검증한다."""
import json
import time
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
state = {'waiting': time.monotonic(), 't': -1, 'events': set(), 'rows': [], 'captures': set(), 'stages': [], 'last': 0, 'released': False, 'impact_times': {}}

def once(name, condition, action):
    if condition and name not in state['events']:
        action()
        state['events'].add(name)

def finish(error=None):
    unreal.unregister_slate_post_tick_callback(state['handle'])
    rows = state['rows']
    ground = [r for r in rows if r['t'] < 15]
    normal = [r for r in rows if 15 <= r['t'] < 17]
    single = [r for r in rows if 17 <= r['t'] < 20]
    double = [r for r in rows if 20 <= r['t'] < 23]
    checks = {
        'error': error,
        'held_combo_order': state['stages'] == [1, 2, 3, 1, 2, 3],
        'materials_ready': bool(rows) and all(r['materials'] for r in rows),
        'every_ground_swing_has_trail': all(any(r['stage'] == stage and r['samples'] >= 3 for r in ground) for stage in [1, 2, 3]),
        'ground_combo_has_no_impact': bool(ground) and all(r['impacts'] == 0 for r in ground),
        'ordinary_jump_has_no_impact': bool(normal) and all(r['impacts'] == 0 for r in normal),
        'single_air_impact_once': bool(single) and single[-1]['impacts'] == 1,
        'double_air_impact_once': bool(double) and double[-1]['impacts'] == 2,
        'air_trail_visible': any(r['samples'] >= 3 and r['phase'] == 'STRIKING' for r in single+double),
        'bounded_geometry': bool(rows) and all(r['samples'] <= 24 and r['active_impacts'] <= 4 for r in rows),
        'cleaned_up': bool(rows) and rows[-1]['samples'] == 0 and rows[-1]['active_impacts'] == 0,
    }
    checks['passed'] = not error and all(value for key, value in checks.items() if key != 'error')
    (root/'Docs/Combat/effects-verification.json').write_text(json.dumps({'checks': checks, 'samples': rows}, ensure_ascii=False, indent=2), encoding='utf-8')
    unreal.log('COMBAT_EFFECTS_CHECK '+str(checks))

def tick(delta):
    try:
        editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
        pawn = unreal.GameplayStatics.get_player_character(world, 0) if world else None
        if not pawn:
            once('pie', time.monotonic()-state['waiting'] > 3, lambda: editor.editor_request_begin_play())
            return
        movement = pawn.get_editor_property('character_movement')
        combat = pawn.get_component_by_class(unreal.CharacterCombatComponent)
        effects = pawn.get_component_by_class(unreal.CombatEffectsComponent)
        if movement.is_falling() and 'settled' not in state['events']:
            return
        once('settled', True, lambda: pawn.set_camera_state_for_verification(.55, 0, 30))
        state['t'] += delta
        t = state['t']
        controller = unreal.GameplayStatics.get_player_controller(world, 0)
        if 'pressed' not in state['events'] and t > .5:
            width, height = controller.get_viewport_size()
            controller.set_mouse_location(width//2, height//2)
            pawn.inject_input_for_verification('LeftMouseButton', True, 1)
            state['events'].add('pressed')
        stage = combat.get_attack_stage()
        if t < 15 and stage and stage != state['last']:
            state['stages'].append(stage)
        state['last'] = stage
        if len(state['stages']) == 6 and combat.get_attack_progress() > .62 and not state['released']:
            pawn.inject_input_for_verification('LeftMouseButton', False, 0)
            state['released'] = True
        pawn.set_virtual_movement_input(unreal.Vector2D())
        once('normal_jump', t > 15.1, lambda: pawn.request_jump())
        once('normal_release', t > 15.2, lambda: pawn.stop_jumping())
        once('single_jump', t > 17.1, lambda: pawn.request_jump())
        once('single_release', t > 17.2, lambda: pawn.stop_jumping())
        once('single_attack', t > 17.4, lambda: pawn.request_attack())
        once('double_jump', t > 20.1, lambda: pawn.request_jump())
        once('double_release', t > 20.2, lambda: pawn.stop_jumping())
        once('double_second', t > 20.4, lambda: pawn.request_jump())
        once('double_second_release', t > 20.5, lambda: pawn.stop_jumping())
        once('double_attack', t > 20.65, lambda: pawn.request_attack())
        phase = str(combat.get_air_attack_phase()).split('.')[-1].split(':')[0]
        row = {'t': t, 'stage': stage, 'phase': phase, 'progress': combat.get_attack_progress(),
               'samples': effects.get_trail_sample_count(), 'active_impacts': effects.get_active_impact_count(),
               'impacts': effects.get_impact_count(), 'swings': effects.get_swing_count(), 'materials': effects.are_materials_ready()}
        state['rows'].append(row)
        capture = None
        if t < 6 and stage and row['samples'] >= 4:
            capture = 'swing_'+str(stage)
        if row['impacts'] and row['impacts'] not in state['impact_times']:
            state['impact_times'][row['impacts']] = unreal.GameplayStatics.get_time_seconds(world)
        if row['active_impacts'] and unreal.GameplayStatics.get_time_seconds(world)-state['impact_times'][row['impacts']] > .06:
            capture = 'impact_'+str(row['impacts'])
        if capture and capture not in state['captures']:
            unreal.SystemLibrary.execute_console_command(world, 'Shot SHOWUI filename='+str(root/'Docs/Combat'/('fx_'+capture+'.png')).replace('\\', '/'))
            state['captures'].add(capture)
        if t > 24:
            finish()
    except Exception as error:
        finish(str(error))

state['handle'] = unreal.register_slate_post_tick_callback(tick)
