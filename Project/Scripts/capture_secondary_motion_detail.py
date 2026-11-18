"""확대 화면에서 머리카락과 로브의 동작을 기록한다."""
import unreal
import time
import json
from pathlib import Path

root = Path(unreal.Paths.project_dir()).resolve()
state = {"waiting": time.monotonic(), "t": 0.0, "events": set(), "captures": set()}

def once(name, condition, action):
    if condition and name not in state["events"]:
        action()
        state["events"].add(name)

def prepare(pawn, world):
    location = pawn.get_actor_location()
    pawn.set_actor_location(unreal.Vector(-250, -250, location.z), False, True)
    pawn.set_actor_rotation(unreal.Rotator(0, 0, 0), True)
    state['origin'] = unreal.Vector(-250, -250, location.z)
    pawn.set_camera_state_for_verification(.88, 90, 18)
    for camera in pawn.get_components_by_class(unreal.CameraComponent):
        camera.set_field_of_view(42)
    unreal.SystemLibrary.execute_console_command(world, "fov 42")
    state["motion_blur"] = unreal.SystemLibrary.get_console_variable_int_value("r.MotionBlurQuality")
    unreal.SystemLibrary.execute_console_command(world, "r.MotionBlurQuality 0")

def tick(delta):
    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    pawn = unreal.GameplayStatics.get_player_character(world, 0) if world else None
    if not pawn:
        once("pie", time.monotonic() - state["waiting"] > 2, lambda: editor.editor_request_begin_play())
        return
    if "prepared" not in state["events"] and pawn.get_editor_property("character_movement").is_falling():
        return
    once("prepared", True, lambda: prepare(pawn, world))
    state["t"] += delta
    t = state["t"]
    pawn.set_virtual_movement_input(unreal.Vector2D(0, 1) if 5 < t < 8 else unreal.Vector2D())
    once("front", t > 3, lambda: pawn.set_camera_state_for_verification(.88, 0, 18))
    once("side", t > 5, lambda: pawn.set_camera_state_for_verification(.88, 90, 18))
    # 각 동작 전에 출발 지점으로 돌아가 건물에 가려지지 않도록 한다.
    once("run_reset", t > 8, lambda: pawn.set_actor_location(state['origin'], False, True))
    once("attack", t > 9, lambda: pawn.inject_input_for_verification("LeftMouseButton", True, 1))
    once("release", t > 11, lambda: pawn.inject_input_for_verification("LeftMouseButton", False, 0))
    once("attack_reset", t > 12.5, lambda: pawn.set_actor_location(state['origin'], False, True))
    once("jump", t > 13, lambda: pawn.request_jump())
    once("jump_release", t > 13.1, lambda: pawn.stop_jumping())
    once("slam", t > 13.35, lambda: pawn.request_attack())
    once("restored_back", t > 16, lambda: pawn.set_camera_state_for_verification(.88, pawn.get_actor_rotation().yaw, 18))
    for at, name in [(2.5, "idle_side"), (4.5, "idle_back"), (7, "run_side"), (9.2, "attack_side"), (10.1, "combo_side"), (13.6, "slam_side"), (14.2, "land_side"), (17, "restored_side")]:
        if t > at and name not in state["captures"]:
            unreal.SystemLibrary.execute_console_command(world, "HighResShot 1600x1200 filename=" + str(root / "Docs/SecondaryMotion" / (name + ".png")).replace("\\", "/"))
            state["captures"].add(name)
    if t > 18:
        unreal.unregister_slate_post_tick_callback(state["handle"])
        unreal.SystemLibrary.execute_console_command(world, "r.MotionBlurQuality " + str(state["motion_blur"]))
        editor.editor_request_end_play()
        (root / "Docs/SecondaryMotion/detail-capture-verification.json").write_text(json.dumps({"passed": True, "captures": sorted(state["captures"])}), encoding="utf-8")
        unreal.log("SECONDARY_DETAIL_CAPTURE_COMPLETE")

def protected_tick(delta):
    try:
        tick(delta)
    except Exception as error:
        unreal.unregister_slate_post_tick_callback(state["handle"])
        unreal.log_error("보조 움직임 확대 캡처 실패: " + str(error))
        (root / "Docs/SecondaryMotion/detail-capture-verification.json").write_text(json.dumps({"passed": False, "error": str(error)}), encoding="utf-8")
        unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_request_end_play()

state["handle"] = unreal.register_slate_post_tick_callback(protected_tick)
