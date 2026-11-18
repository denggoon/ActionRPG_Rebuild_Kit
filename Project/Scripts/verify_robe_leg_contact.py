"""각 LOD의 걷기·점프에서 다리와 로브의 형태를 기록한다."""
import unreal
import time
import json
import math
from pathlib import Path

root = Path(unreal.Paths.project_dir()).resolve()
reference = globals().get('leg_reference', False)
output = root / ('Docs/SecondaryMotion/LegContactOriginal' if reference else 'Docs/SecondaryMotion/LegContact')
output.mkdir(parents=True, exist_ok=True)
state = {'waiting': time.monotonic(), 't': 0.0, 'events': set(), 'captures': [], 'rows': []}

def tick(delta):
    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    pawn = unreal.GameplayStatics.get_player_character(world, 0) if world else None
    if not pawn:
        if 'pie' not in state['events'] and time.monotonic() - state['waiting'] > 2:
            state['events'].add('pie')
            state['editor_camera'] = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(unreal.CameraActor, unreal.Vector())
            state['editor_camera'].set_actor_label('LegContactReviewCamera')
            editor.editor_request_begin_play()
        return
    if 'ready' not in state['events']:
        if pawn.character_movement.is_falling():
            return
        state['events'].add('ready')
        if reference:
            original = unreal.load_asset('/Game/Ported/TestLevel/RunLoopRepair/Seoyoon_RunLoop/SkeletalMeshes/Seoyoon_RunLoop')
            pawn.mesh.set_skeletal_mesh_asset(original)
        state['origin'] = pawn.get_actor_location()
        state['blur'] = unreal.SystemLibrary.get_console_variable_int_value('r.MotionBlurQuality')
        unreal.SystemLibrary.execute_console_command(world, 'r.MotionBlurQuality 0')
        state['camera'] = next(actor for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.CameraActor) if actor.get_actor_label() == 'LegContactReviewCamera')
        state['camera'].get_component_by_class(unreal.CameraComponent).set_field_of_view(40)
        state['camera'].get_component_by_class(unreal.CameraComponent).set_editor_property('constrain_aspect_ratio', False)
        unreal.GameplayStatics.get_player_controller(world, 0).set_view_target_with_blend(state['camera'], 0)
        pawn.set_actor_rotation(unreal.Rotator(0, 0, 0), True)
        pawn.set_camera_state_for_verification(1.0, 135, 12)
    state['t'] += delta
    t = state['t']
    phase = min(2, int(t / 5))
    local = t - phase * 5
    if state.get('phase') != phase:
        state['phase'] = phase
        pawn.mesh.set_forced_lod(phase + 1)
        pawn.set_virtual_movement_input(unreal.Vector2D())
        pawn.set_actor_location(state['origin'], False, True)
    pawn.set_virtual_movement_input(unreal.Vector2D(0, -.42) if .5 < local < 2 else unreal.Vector2D())
    position = pawn.get_actor_location()
    offset = unreal.MathLibrary.rotate_angle_axis(unreal.Vector(420, -210, 60), pawn.get_actor_rotation().yaw, unreal.Vector(0, 0, 1))
    camera_position = position + offset
    state['camera'].set_actor_location_and_rotation(camera_position, unreal.MathLibrary.find_look_at_rotation(camera_position, position + unreal.Vector(0, 0, -10)), False, True)
    jump = 'jump' + str(phase)
    if local > 2.5 and jump not in state['events']:
        state['events'].add(jump)
        pawn.request_jump()
    if local > 2.6:
        pawn.stop_jumping()
    for at, label in [(1.2, 'walk'), (2.8, 'jump-rise'), (3.05, 'jump-apex'), (3.4, 'fall'), (4.6, 'recovered')]:
        name = f'lod{phase}-{label}'
        if local > at and name not in state['captures']:
            state['captures'].append(name)
            unreal.SystemLibrary.execute_console_command(world, 'HighResShot 1000x1000 filename=' + (output / (name + '.png')).as_posix())
    names = ['RightUpLeg', 'RightLeg', 'RightFoot', 'Robe_R_Front_00', 'Robe_R_Front_01', 'Robe_R_Front_02']
    state['rows'].append({'time': t, 'lod': phase, 'bones': {name: [getattr(pawn.mesh.get_socket_location(name), axis) for axis in ['x', 'y', 'z']] for name in names}})
    if t > 15:
        pawn.set_virtual_movement_input(unreal.Vector2D())
        pawn.mesh.set_forced_lod(0)
        unreal.SystemLibrary.execute_console_command(world, 'r.MotionBlurQuality ' + str(state['blur']))
        unreal.unregister_slate_post_tick_callback(state['handle'])
        rows = state['rows']
        segments = {}
        for lod in range(3):
            segments[str(lod)] = {}
            for name, first, second in [('thigh', 'RightUpLeg', 'RightLeg'), ('calf', 'RightLeg', 'RightFoot')]:
                lengths = [math.dist(row['bones'][first], row['bones'][second]) for row in rows if row['lod'] == lod]
                segments[str(lod)][name] = [min(lengths), max(lengths)]
        finite = all(math.isfinite(value) for row in rows for point in row['bones'].values() for value in point)
        intact = all(bounds[0] > 1 and bounds[1] - bounds[0] < .1 for lod in segments.values() for bounds in lod.values())
        checks = {'finite': finite, 'segments_cm': segments, 'leg_not_collapsed': intact, 'passed': finite and intact and len(state['captures']) == 15}
        (output / 'verification.json').write_text(json.dumps({'checks': checks, 'captures': state['captures'], 'rows': rows}, ensure_ascii=False, indent=2), encoding='utf-8')
        editor.editor_request_end_play()
        state['cleanup_handle'] = unreal.register_slate_post_tick_callback(cleanup)
        unreal.log('ROBE_LEG_CONTACT_CAPTURE_COMPLETE')

def cleanup(delta):
    if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world():
        return
    unreal.get_editor_subsystem(unreal.EditorActorSubsystem).destroy_actor(state['editor_camera'])
    unreal.unregister_slate_post_tick_callback(state['cleanup_handle'])

def protected_tick(delta):
    try:
        tick(delta)
    except Exception as error:
        unreal.unregister_slate_post_tick_callback(state['handle'])
        unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_request_end_play()
        if state.get('editor_camera'):
            unreal.get_editor_subsystem(unreal.EditorActorSubsystem).destroy_actor(state['editor_camera'])
        unreal.log_error('로브·다리 검사 실패: ' + str(error))

state['handle'] = unreal.register_slate_post_tick_callback(protected_tick)
