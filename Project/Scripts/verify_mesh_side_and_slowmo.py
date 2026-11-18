"""정상 프레임과 저속 재생의 측면 변형·잔상을 분리해 기록한다."""
import unreal
import time
import json
from pathlib import Path
root = Path(unreal.Paths.project_dir()).resolve()
output = root / 'Docs/SecondaryMotion/MeshIntegrity/Side'
output.mkdir(parents=True, exist_ok=True)
state = {'waiting': time.monotonic(), 'events': set(), 'rows': []}

def cleanup(delta):
    if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world():
        return
    unreal.get_editor_subsystem(unreal.EditorActorSubsystem).destroy_actor(state['editor_camera'])
    unreal.unregister_slate_post_tick_callback(state['cleanup'])

def tick(delta):
    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    pawn = unreal.GameplayStatics.get_player_character(world, 0) if world else None
    if not pawn:
        if 'pie' not in state['events'] and time.monotonic() - state['waiting'] > 2:
            state['events'].add('pie')
            camera = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(unreal.CameraActor, unreal.Vector())
            camera.set_actor_label('MeshIntegritySideCamera')
            state['editor_camera'] = camera
            editor.editor_request_begin_play()
        return
    if 'start' not in state:
        if pawn.character_movement.is_falling():
            return
        state['start'] = unreal.GameplayStatics.get_time_seconds(world)
        state['origin'] = pawn.get_actor_location()
        state['aa'] = unreal.SystemLibrary.get_console_variable_int_value('r.AntiAliasingMethod')
        state['motion_blur_default'] = unreal.SystemLibrary.get_console_variable_int_value('r.DefaultFeature.MotionBlur')
        state['camera'] = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.CameraActor) if a.get_actor_label() == 'MeshIntegritySideCamera')
        camera = state['camera'].get_component_by_class(unreal.CameraComponent)
        camera.set_field_of_view(40)
        camera.set_editor_property('constrain_aspect_ratio', False)
        unreal.GameplayStatics.get_player_controller(world, 0).set_view_target_with_blend(state['camera'], 0)
    t = unreal.GameplayStatics.get_time_seconds(world) - state['start']
    if t > 2 and 'slow' not in state['events']:
        state['events'].add('slow')
        pawn.set_actor_location(state['origin'], False, True)
        unreal.GameplayStatics.set_global_time_dilation(world, .1)
    if t > 3.5 and 'normal' not in state['events']:
        state['events'].add('normal')
        unreal.GameplayStatics.set_global_time_dilation(world, 1)
        pawn.set_actor_location(state['origin'], False, True)
    if t > 4 and 'no-aa' not in state['events']:
        state['events'].add('no-aa')
        unreal.SystemLibrary.execute_console_command(world, 'r.AntiAliasingMethod 0')
    pawn.set_virtual_movement_input(unreal.Vector2D(0, -.42))
    position = pawn.get_actor_location()
    offset = unreal.MathLibrary.rotate_angle_axis(unreal.Vector(30, -420, 70), pawn.get_actor_rotation().yaw, unreal.Vector(0, 0, 1))
    location = position + offset
    state['camera'].set_actor_location_and_rotation(location, unreal.MathLibrary.find_look_at_rotation(location, position + unreal.Vector(0, 0, 35)), False, True)
    for at, name in [(1.2, 'normal-tsr'), (2.45, 'slowmo-side'), (3.05, 'slowmo-side-second'), (4.7, 'normal-without-aa')]:
        if t > at and name not in state['events']:
            state['events'].add(name)
            unreal.SystemLibrary.execute_console_command(world, 'Shot SHOWUI filename=' + (output / (name + '.png')).as_posix())
    state['rows'].append({'time': t, 'position': [position.x, position.y, position.z]})
    if t > 5.2:
        pawn.set_virtual_movement_input(unreal.Vector2D())
        unreal.GameplayStatics.set_global_time_dilation(world, 1)
        unreal.SystemLibrary.execute_console_command(world, 'r.AntiAliasingMethod ' + str(state['aa']))
        unreal.unregister_slate_post_tick_callback(state['handle'])
        (output / 'verification.json').write_text(json.dumps({'completed': True, 'motion_blur_default': state['motion_blur_default'], 'aa': state['aa'], 'events': sorted(state['events'])}, ensure_ascii=False, indent=2), encoding='utf-8')
        editor.editor_request_end_play()
        state['cleanup'] = unreal.register_slate_post_tick_callback(cleanup)
        unreal.log('MESH_SIDE_SLOWMO_CAPTURE_COMPLETE')

state['handle'] = unreal.register_slate_post_tick_callback(tick)
