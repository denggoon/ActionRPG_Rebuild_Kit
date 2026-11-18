"""실제 게임 재질로 고정 자세와 거리를 맞춰 표면을 비교한다."""
import unreal
import time
import shutil
from pathlib import Path

root = Path(unreal.Paths.project_dir()).resolve()
comparison = root / 'Content/SurfaceSeamReview/SkeletalMeshes/Seoyoon_SecondaryMotion.uasset'
if not comparison.exists():
    comparison.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(root / 'Saved/SurfaceSeamBackup/Content/Characters/Seoyoon/SecondaryMotion/Seoyoon_SecondaryMotion/SkeletalMeshes/Seoyoon_SecondaryMotion.uasset', comparison)
unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(['/Game/SurfaceSeamReview'], True)
stage = 'After' if (root / 'Saved/SurfaceSeamsAfter.flag').exists() else 'Before'
output = root / 'Docs/Animation/SurfaceSeams' / stage
state = {'start': time.monotonic(), 'index': 0, 'ready': False, 'last': 0}
state['editor_camera'] = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(unreal.CameraActor, unreal.Vector())
state['editor_camera'].set_actor_label('SurfaceSeamReviewCamera')
cases = [
    ('reference-back', 'Locomotion/Animations/A_Seoyoon_Idle', 0.2, (0, 3.5, 1.35)),
    ('back', 'Locomotion/Animations/A_Seoyoon_Idle', 0.2, (0, 3.5, 1.35)),
    ('reference-back-close', 'Locomotion/Animations/A_Seoyoon_Idle', 0.2, (0.5, 1.6, 1.35)),
    ('back-close', 'Locomotion/Animations/A_Seoyoon_Idle', 0.2, (0.5, 1.6, 1.35)),
    ('idle-front', 'Locomotion/Animations/A_Seoyoon_Idle', 0.2, (0, -3.5, 1.35)),
    ('idle-side', 'Locomotion/Animations/A_Seoyoon_Idle', 0.2, (3.5, -0.1, 1.35)),
    ('idle-neck', 'Locomotion/Animations/A_Seoyoon_Idle', 0.2, (0.5, -1.35, 1.45)),
    ('idle-neck-lod1', 'Locomotion/Animations/A_Seoyoon_Idle', 0.2, (0.5, -1.35, 1.45)),
    ('idle-neck-lod2', 'Locomotion/Animations/A_Seoyoon_Idle', 0.2, (0.5, -1.35, 1.45)),
    ('jump', 'Locomotion/Animations/A_Seoyoon_JumpStart', 0.28, (0.6, -4.5, 1.15)),
    ('raise', 'Combat/Animations/A_Seoyoon_AirSlamRaise', 0.1, (0.4, -4.5, 1.15)),
    ('attack', 'Combat/Animations/A_Seoyoon_Attack1', 0.3, (0.5, -4.5, 1.15)),
    ('happy', 'IdleVariations/Animations/A_Seoyoon_Happy', 2.5, (0.5, -4.5, 1.15)),
    ('bashful', 'IdleVariations/Animations/A_Seoyoon_Bashful', 3, (0.5, -4.5, 1.15)),
]

def tick(delta):
    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    pawn = unreal.GameplayStatics.get_player_character(world, 0) if world else None
    if not pawn:
        if not state.get('requested'):
            state['requested'] = True
            editor.editor_request_begin_play()
        return
    now = time.monotonic()
    if not state['ready']:
        if pawn.character_movement.is_falling():
            return
        state['ready'] = True
        state['pawn'] = pawn
        state['mesh'] = pawn.mesh.get_editor_property('skeletal_mesh_asset')
        state['reference'] = unreal.load_asset('/Game/SurfaceSeamReview/SkeletalMeshes/Seoyoon_SecondaryMotion')
        assert state['reference'], '수정 전 비교 메시가 필요함'
        pawn.set_actor_location(pawn.get_actor_location() + unreal.Vector(0, 0, 2000), False, True)
        state['origin'] = pawn.get_actor_location()
        state['base'] = pawn.get_actor_location() - unreal.Vector(0, 0, pawn.capsule_component.get_scaled_capsule_half_height())
        pawn.set_actor_tick_enabled(False)
        pawn.character_movement.disable_movement()
        pawn.mesh.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
        pawn.mesh.set_forced_lod(1)
        state['camera'] = next(actor for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.CameraActor) if actor.get_actor_label() == 'SurfaceSeamReviewCamera')
        state['camera'].get_component_by_class(unreal.CameraComponent).set_field_of_view(40)
        state['camera'].get_component_by_class(unreal.CameraComponent).set_editor_property('constrain_aspect_ratio', False)
        unreal.GameplayStatics.get_player_controller(world, 0).set_view_target_with_blend(state['camera'], 0)
        unreal.SystemLibrary.execute_console_command(world, 'r.MotionBlurQuality 0')
        state['last'] = now - 2
    if now - state['last'] < 1.5:
        return
    if state.get('pending'):
        name = cases[state['index']][0]
        unreal.SystemLibrary.execute_console_command(world, 'HighResShot 1000x1000 filename=' + (output / (name + '.png')).as_posix())
        state['pending'] = False
        state['index'] += 1
        state['last'] = now
        return
    if state['index'] >= len(cases):
        unreal.unregister_slate_post_tick_callback(state['handle'])
        editor.editor_request_end_play()
        state['cleanup'] = unreal.register_slate_post_tick_callback(cleanup)
        unreal.log('SURFACE_SEAMS_CAPTURED_' + stage)
        return
    name, path, position, eye = cases[state['index']]
    pawn.mesh.set_skeletal_mesh_asset(state['reference'] if name.startswith('reference-') else state['mesh'])
    pawn.mesh.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
    pawn.mesh.set_forced_lod(3 if 'lod2' in name else 2 if 'lod1' in name else 1)
    pawn.mesh.play_animation(unreal.load_asset('/Game/Characters/Seoyoon/' + path), False)
    pawn.mesh.set_position(position, False)
    pawn.mesh.set_editor_property('bPauseAnims', False)
    pawn.mesh.set_play_rate(0)
    base = state['base']
    location = base + unreal.Vector(eye[1] * -160, eye[0] * 160, eye[2] * 160)
    target = base + unreal.Vector(0, 0, (1.42 if 'neck' in name else 1.1) * 160)
    state['camera'].set_actor_location_and_rotation(location, unreal.MathLibrary.find_look_at_rotation(location, target), False, True)
    state['last'] = now
    state['pending'] = True

def cleanup(delta):
    if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world():
        return
    unreal.get_editor_subsystem(unreal.EditorActorSubsystem).destroy_actor(state['editor_camera'])
    unreal.unregister_slate_post_tick_callback(state['cleanup'])

state['handle'] = unreal.register_slate_post_tick_callback(tick)
