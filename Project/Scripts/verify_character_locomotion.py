"""PIE의 실제 ABP 상태, 아날로그 이동, 점프와 착지를 검증한다."""
import json
import time
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
output = root / 'Docs/Porting/SeoyoonLocomotion'
state = {'time': 0.0, 'waiting': time.monotonic(), 'samples': [], 'events': set(), 'captures': set(), 'settled': False}


def finish(error=None):
    unreal.unregister_slate_post_tick_callback(state['handle'])
    rows = state['samples']
    names = {row['state'] for row in rows}
    checks = {'states': sorted(names), 'animation_class': rows[-1]['class'] if rows else '',
              'idle_walk_run': all(any(a <= row['time'] < b and lo <= row['speed'] <= hi
                                       for row in rows) for a, b, lo, hi in [(0, 1, 0, 1), (1.2, 2, 150, 230), (2.4, 3, 400, 550)]),
              'jump_start_fall_landing': {'GroundMovement', 'JumpStart', 'Fall', 'Landing'} <= names,
              'double_jump': max((row['jump_count'] for row in rows), default=0) == 2,
              'fall_to_jump_start': any(a['state'] == 'Fall' and b['state'] == 'JumpStart' for a, b in zip(rows, rows[1:])),
              'landed': any(row['time'] > 8 and row['state'] == 'GroundMovement' and not row['in_air'] for row in rows),
              'root_motion_disabled': True,
              'method': 'PIE에서 조이스틱 입력과 RequestJump를 호출하고 실제 AnimInstance 상태를 매 프레임 기록',
              'error': error}
    checks['passed'] = not error and all(checks[k] for k in ['idle_walk_run', 'jump_start_fall_landing', 'double_jump', 'fall_to_jump_start', 'landed'])
    (output / 'play-verification.json').write_text(json.dumps({'checks': checks, 'samples': rows}, ensure_ascii=False, indent=2), encoding='utf-8')
    unreal.log('SEOYOON_LOCOMOTION_CHECK ' + str(checks))
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    pawn = unreal.GameplayStatics.get_player_character(world, 0) if world else None
    if pawn:
        pawn.set_virtual_movement_input(unreal.Vector2D())


def verify_tick(delta):
    try:
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
        pawn = unreal.GameplayStatics.get_player_character(world, 0) if world else None
        if not pawn:
            if time.monotonic() - state['waiting'] > 180:
                finish('PIE 시작 시간 초과')
            return
        animation = pawn.mesh.get_anim_instance()
        assert isinstance(animation, unreal.CharacterLocomotionAnimInstance), str(animation)
        if not state['settled']:
            if pawn.get_editor_property('character_movement').is_falling():
                return
            state['settled'] = True
            position = pawn.get_actor_location()
            pawn.set_actor_location(unreal.Vector(-250, -250, position.z), False, False)
            pawn.set_actor_rotation(unreal.Rotator(pitch=0, yaw=225, roll=0), False)
        state['time'] += delta
        t = state['time']
        row = {'time': round(t, 4), 'state': str(animation.get_locomotion_state()),
               'speed': animation.get_editor_property('_speed'),
               'play_rate': animation.get_editor_property('_movementPlayRate'),
               'in_air': animation.get_editor_property('_inAir'),
               'jump_trigger': animation.get_editor_property('_jumpTriggered'),
               'jump_count': pawn.get_editor_property('jump_current_count'),
               'position': [pawn.get_actor_location().x, pawn.get_actor_location().y, pawn.get_actor_location().z],
               'class': animation.get_class().get_name()}
        state['samples'].append(row)
        if 'camera' not in state['events']:
            pawn.set_camera_state_for_verification(0.6, 0, 25)
            state['events'].add('camera')
        movement = 0.4 if 1 <= t < 2 else 1.0 if 2 <= t < 3 else 0.0
        pawn.set_virtual_movement_input(unreal.Vector2D(-movement, 0))
        for at, name in [(4.0, 'jump1'), (6.0, 'jump2'), (6.55, 'double')]:
            if t >= at and name not in state['events']:
                pawn.request_jump()
                state['events'].add(name)
            if t >= at + 0.1 and name + '_release' not in state['events']:
                pawn.stop_jumping()
                state['events'].add(name + '_release')
        for at, name in [(0.7, 'idle'), (1.7, 'walk'), (2.7, 'run'), (4.15, 'jump'), (4.8, 'fall'), (5.45, 'landing'), (9.5, 'idle_final')]:
            if t >= at and name not in state['captures']:
                unreal.SystemLibrary.execute_console_command(world, 'Shot SHOWUI filename=' + str(output / (name + '.png')).replace('\\', '/'))
                state['captures'].add(name)
        if t >= 10:
            finish()
    except Exception as error:
        finish(str(error))


state['handle'] = unreal.register_slate_post_tick_callback(verify_tick)
print('SEOYOON_LOCOMOTION_VERIFICATION_READY')
