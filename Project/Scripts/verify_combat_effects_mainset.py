"""필드의 네 그래픽 모드에서 지상 궤적과 공중 착지 연출을 확인한다."""
import json
import time
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
styles = ['ORIGINAL', 'ZELDA', 'MABINOGI_MOBILE', 'TREE_OF_SAVIOR']
state = {'waiting': time.monotonic(), 't': -1, 'events': set(), 'rows': [], 'captures': set(), 'style': -1}

def once(name, condition, action):
    if condition and name not in state['events']:
        action()
        state['events'].add(name)

def finish(error=None):
    unreal.unregister_slate_post_tick_callback(state['handle'])
    checks = {'error': error}
    for index, name in enumerate(styles):
        rows = [r for r in state['rows'] if r['style'] == name]
        checks[name] = {
            'ground_trail': any(r['samples'] >= 3 and r['stage'] > 0 for r in rows),
            'ground_has_no_impact': all(r['impacts'] == index for r in rows if r['local_t'] < 4.2),
            'air_impact_once': bool(rows) and rows[-1]['impacts'] == index+1,
            'cleaned_up': bool(rows) and rows[-1]['samples'] == 0 and rows[-1]['active_impacts'] == 0,
        }
        checks[name]['passed'] = all(checks[name].values())
    checks['passed'] = not error and all(checks[name]['passed'] for name in styles)
    (root/'Docs/Combat/effects-mainset-verification.json').write_text(json.dumps({'checks': checks, 'samples': state['rows']}, ensure_ascii=False, indent=2), encoding='utf-8')
    unreal.log('COMBAT_EFFECTS_MAINSET_CHECK '+str(checks))
    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_request_end_play()

def tick(delta):
    try:
        editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
        pawn = unreal.GameplayStatics.get_player_character(world, 0) if world else None
        if not pawn:
            once('pie', time.monotonic()-state['waiting'] > 4, lambda: editor.editor_request_begin_play())
            return
        movement = pawn.get_editor_property('character_movement')
        if 'settled' not in state['events']:
            if movement.is_falling():
                return
            state['origin'] = pawn.get_actor_location()
            pawn.set_camera_state_for_verification(.85, 0, 30)
            state['events'].add('settled')
        state['t'] += delta
        t = state['t']
        index = max(0, int(t//8))
        if index >= len(styles):
            finish()
            return
        local = t-index*8
        combat = pawn.get_component_by_class(unreal.CharacterCombatComponent)
        effects = pawn.get_component_by_class(unreal.CombatEffectsComponent)
        if state['style'] != index:
            combat.cancel_attack()
            pawn.set_actor_location(state['origin'], False, False)
            pawn.set_actor_rotation(unreal.Rotator(pitch=0, yaw=180, roll=0), False)
            for attempt in range(4):
                name = str(pawn.get_look_style()).split('.')[-1].split(':')[0]
                if name == styles[index]:
                    break
                pawn.toggle_stylized_look()
            state['style'] = index
        pawn.set_virtual_movement_input(unreal.Vector2D())
        once(f'{index}_ground', local > .5, lambda: pawn.request_attack())
        for stage in [1, 2]:
            once(f'{index}_queue{stage}', combat.get_attack_stage() == stage and combat.get_attack_progress() > .35, lambda: pawn.request_attack())
        once(f'{index}_jump', local > 4.2, lambda: pawn.request_jump())
        once(f'{index}_jump_release', local > 4.3, lambda: pawn.stop_jumping())
        once(f'{index}_air', local > 4.55, lambda: pawn.request_attack())
        row = {'style': styles[index], 'local_t': local, 'stage': combat.get_attack_stage(),
               'samples': effects.get_trail_sample_count(), 'impacts': effects.get_impact_count(), 'active_impacts': effects.get_active_impact_count()}
        state['rows'].append(row)
        capture = None
        if row['stage'] == 1 and row['samples'] >= 4:
            capture = 'swing'
        if row['active_impacts'] and 5.0 < local < 5.2:
            capture = 'impact'
        key = f'{styles[index]}_{capture}'
        if capture and key not in state['captures']:
            unreal.SystemLibrary.execute_console_command(world, 'Shot SHOWUI filename='+str(root/'Docs/Combat'/('fx_main_'+key+'.png')).replace('\\', '/'))
            state['captures'].add(key)
    except Exception as error:
        finish(str(error))

state['handle'] = unreal.register_slate_post_tick_callback(tick)
