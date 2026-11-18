"""풀밭과 석재 바닥에서 충격파 위치를 실제 캐릭터 발밑 높이와 비교한다."""
import json
import time
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
state = {'waiting': time.monotonic(), 't': 0, 'events': set(), 'rows': [], 'case': -1, 'impact_time': None, 'captured': set()}

def once(key, condition, action):
    if condition and key not in state['events']:
        action()
        state['events'].add(key)

def finish(error=None):
    unreal.unregister_slate_post_tick_callback(state['handle'])
    checks = {'error': error}
    cases = state.get('cases', [])
    for name, location in cases:
        rows = [r for r in state['rows'] if r['case'] == name]
        impacts = [r for r in rows if r['new_impact']]
        checks[name] = {
            'impact_once': len(impacts) == 1,
            'maximum_height_error_cm': max((abs(r['height_error']) for r in impacts), default=999),
            'maximum_horizontal_offset_cm': max((r['horizontal_error'] for r in impacts), default=999),
        }
        check = checks[name]
        check['passed'] = check['impact_once'] and check['maximum_height_error_cm'] < 15 and 60 < check['maximum_horizontal_offset_cm'] < 70
    checks['passed'] = not error and len(cases) >= 2 and all(checks[name]['passed'] for name, location in cases)
    (root/'Docs/Combat/impact-ground-contact-verification.json').write_text(json.dumps({'checks': checks, 'samples': state['rows']}, ensure_ascii=False, indent=2), encoding='utf-8')
    unreal.log('IMPACT_GROUND_CONTACT_CHECK '+str(checks))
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
        capsule = pawn.get_editor_property('capsule_component')
        combat = pawn.get_component_by_class(unreal.CharacterCombatComponent)
        effects = pawn.get_component_by_class(unreal.CombatEffectsComponent)
        if 'cases' not in state:
            if movement.is_falling():
                return
            state['cases'] = [('grass', pawn.get_actor_location())]
            for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
                name = actor.get_actor_label()
                if name in ['BP_Ground_Bricks2', 'BP_Ground_Bricks5']:
                    center, extent = actor.get_actor_bounds(True)
                    state['cases'].append((name, unreal.Vector(center.x, center.y, center.z+extent.z+capsule.get_scaled_capsule_half_height()+100)))
                    unreal.log('IMPACT_STONE_TEST_LOCATION '+name+' '+str(state['cases'][-1][1]))
            pawn.set_camera_state_for_verification(.8, 0, 35)
        state['t'] += delta
        index = int(state['t']//5)
        if index >= len(state['cases']):
            finish()
            return
        name, location = state['cases'][index]
        local = state['t']-index*5
        if index != state['case']:
            combat.cancel_attack()
            pawn.set_actor_location(location, False, False)
            movement.stop_movement_immediately()
            pawn.set_actor_rotation(unreal.Rotator(pitch=0, yaw=180, roll=0), False)
            state['case'] = index
            state['impact_time'] = None
            state['last_count'] = effects.get_impact_count()
        pawn.set_virtual_movement_input(unreal.Vector2D())
        once(name+'_jump', local > .8 and not movement.is_falling(), lambda: pawn.request_jump())
        once(name+'_release', local > .9 and name+'_jump' in state['events'], lambda: pawn.stop_jumping())
        once(name+'_attack', local > 1.1 and movement.is_falling() and name+'_jump' in state['events'], lambda: pawn.request_attack())
        count = effects.get_impact_count()
        new_impact = count > state['last_count']
        position = pawn.get_actor_location()
        impact = effects.get_last_impact_location()
        state['rows'].append({'case': name, 'local_t': local, 'new_impact': new_impact, 'impacts': count,
            'height_error': impact.z-(position.z-capsule.get_scaled_capsule_half_height()),
            'horizontal_error': ((impact.x-position.x)**2+(impact.y-position.y)**2)**.5,
            'impact': [impact.x, impact.y, impact.z], 'pawn': [position.x, position.y, position.z]})
        state['last_count'] = count
        if new_impact:
            state['impact_time'] = unreal.GameplayStatics.get_time_seconds(world)
        if state['impact_time'] is not None:
            elapsed = unreal.GameplayStatics.get_time_seconds(world)-state['impact_time']
            for moment in [.05, .18, .32]:
                key = name+'_'+str(moment)
                if elapsed > moment and key not in state['captured']:
                    unreal.SystemLibrary.execute_console_command(world, 'Shot SHOWUI filename='+str(root/'Docs/Combat'/('ground_contact_'+key+'.png')).replace('\\', '/'))
                    state['captured'].add(key)
                    break
    except Exception as error:
        finish(str(error))

state['handle'] = unreal.register_slate_post_tick_callback(tick)
