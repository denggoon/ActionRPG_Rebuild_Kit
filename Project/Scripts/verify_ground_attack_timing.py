"""구간별 가속과 전체 콤보 시간·전진 거리를 실제 PIE에서 측정한다."""
import json
import time
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
state = {'waiting': time.monotonic(), 't': 0, 'events': set(), 'rows': [], 'entries': [], 'last': 0, 'settled': False}

def tick(delta):
    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    pawn = unreal.GameplayStatics.get_player_character(world, 0) if world else None
    if not pawn:
        if time.monotonic()-state['waiting'] > 3 and 'pie' not in state['events']:
            editor.editor_request_begin_play()
            state['events'].add('pie')
        return
    movement = pawn.get_editor_property('character_movement')
    if not state['settled']:
        if movement.is_falling():
            return
        position = pawn.get_actor_location()
        pawn.set_actor_location(unreal.Vector(-400, -400, position.z), False, False)
        pawn.set_actor_rotation(unreal.Rotator(pitch=0, yaw=225, roll=0), False)
        pawn.set_camera_state_for_verification(.7, 0, 30)
        state['settled'] = True
    state['t'] += delta
    pawn.set_virtual_movement_input(unreal.Vector2D())
    combat = pawn.get_component_by_class(unreal.CharacterCombatComponent)
    if state['t'] > .5 and 'attack' not in state['events']:
        pawn.request_attack()
        state['events'].add('attack')
    stage = combat.get_attack_stage()
    settings = combat.get_editor_property('_attackSet')
    stages = settings.get_editor_property('_stages')
    rate = pawn.mesh.get_anim_instance().montage_get_play_rate(stages[stage-1].get_editor_property('_montage')) if stage else 0
    position = pawn.get_actor_location()
    world_time = unreal.GameplayStatics.get_time_seconds(world)
    if stage != state['last']:
        state['entries'].append({'stage': stage, 'time': world_time, 'position': [position.x, position.y]})
        state['last'] = stage
    if stage in [1, 2] and combat.get_attack_progress() > .35 and stage not in state['events']:
        pawn.request_attack()
        state['events'].add(stage)
    state['rows'].append({'stage': stage, 'progress': combat.get_attack_progress(), 'rate': rate, 'time': world_time})
    if state['t'] > 5:
        unreal.unregister_slate_post_tick_callback(state['handle'])
        entries = state['entries']
        active = [entry for entry in entries if entry['stage']]
        end = next((entry for entry in entries if entry['stage'] == 0), None)
        durations = [b['time']-a['time'] for a,b in zip(entries, entries[1:]) if a['stage']]
        distances = [((b['position'][0]-a['position'][0])**2+(b['position'][1]-a['position'][1])**2)**.5 for a,b in zip(entries, entries[1:]) if a['stage']]
        total = end['time']-active[0]['time'] if end and active else 999
        original = sum(stage_settings.get_editor_property('_montage').get_play_length() for stage_settings in stages)
        checks = {'stage_order': [entry['stage'] for entry in active], 'durations_seconds': durations, 'total_seconds': total,
                  'original_seconds': original, 'advance_cm': distances, 'faster_combo': 1.5 < total < original*.7,
                  'advance_preserved': len(distances) == 3 and all(abs(value-expected) < 7 for value,expected in zip(distances,[90,110,180])),
                  'each_swing_accelerates': all(any(row['stage'] == stage and row['rate'] >= 2 for row in state['rows']) for stage in [1,2,3])}
        checks['passed'] = checks['stage_order'] == [1,2,3] and all(checks[key] for key in ['faster_combo','advance_preserved','each_swing_accelerates'])
        (root/'Docs/Combat/ground-timing-verification.json').write_text(json.dumps({'checks': checks, 'samples': state['rows']}, ensure_ascii=False, indent=2), encoding='utf-8')
        unreal.log('GROUND_ATTACK_TIMING_CHECK '+str(checks))

state['handle'] = unreal.register_slate_post_tick_callback(tick)
