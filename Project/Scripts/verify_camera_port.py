"""Unity 카메라 상태별 위치와 캐릭터 전방축 보정을 PIE에서 검증한다."""
import json
from pathlib import Path
import unreal

report_path = Path(unreal.Paths.project_dir()).resolve() / "Docs/Porting/TestLevel-camera-check.json"
state = {"elapsed": 0.0, "stage": 0, "samples": {}}


def vector(value):
    return [round(value.x, 2), round(value.y, 2), round(value.z, 2)]


def sample(name, pawn, camera):
    state["samples"][name] = vector(camera.get_world_location() - pawn.get_actor_location())


def tick(delta):
    try:
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
        pawn = unreal.GameplayStatics.get_player_character(world, 0)
        camera = pawn.get_component_by_class(unreal.CameraComponent)
        state["elapsed"] += delta
        elapsed = state["elapsed"]
        if state["stage"] == 0:
            sample("default", pawn, camera)
            state["mesh_yaw"] = round(pawn.mesh.get_editor_property("relative_rotation").yaw, 2)
            pawn.set_camera_state_for_verification(1.0, 0.0, 43.18)
            state["stage"] = 1
        elif state["stage"] == 1 and elapsed > 0.25:
            sample("close_up", pawn, camera)
            pawn.set_camera_state_for_verification(-1.0, 0.0, 43.18)
            state["stage"] = 2
        elif state["stage"] == 2 and elapsed > 0.5:
            sample("zoom_out", pawn, camera)
            pawn.set_camera_state_for_verification(0.0, 90.0, 43.18)
            state["stage"] = 3
        elif state["stage"] == 3 and elapsed > 0.75:
            sample("orbit_90", pawn, camera)
            pawn.set_camera_state_for_verification(0.0, 90.0, 88.0)
            state["stage"] = 4
        elif state["stage"] == 4 and elapsed > 1.0:
            sample("top_down", pawn, camera)
            samples = state["samples"]
            checks = {
                "mesh_yaw": state["mesh_yaw"],
                "samples": samples,
                "default_distance_cm": round(sum(v * v for v in samples["default"]) ** 0.5, 2),
                "close_up_distance_cm": round(sum(v * v for v in samples["close_up"]) ** 0.5, 2),
                "zoom_out_distance_cm": round(sum(v * v for v in samples["zoom_out"]) ** 0.5, 2),
            }
            checks["passed"] = (
                abs(checks["mesh_yaw"] + 90.0) < 0.1
                and checks["close_up_distance_cm"] < checks["default_distance_cm"]
                and checks["zoom_out_distance_cm"] > checks["default_distance_cm"]
                and samples["orbit_90"][0] > 0 and samples["orbit_90"][1] < 0
                and samples["top_down"][2] > 1000
            )
            report_path.write_text(json.dumps(checks, ensure_ascii=False, indent=2), encoding="utf-8")
            unreal.unregister_slate_post_tick_callback(state["handle"])
            unreal.log("TESTLEVEL_CAMERA_CHECK " + str(checks))
    except Exception as error:
        unreal.unregister_slate_post_tick_callback(state["handle"])
        report_path.write_text(json.dumps({"passed": False, "error": str(error)}, ensure_ascii=False, indent=2), encoding="utf-8")
        unreal.log_error(str(error))


state["handle"] = unreal.register_slate_post_tick_callback(tick)
print("카메라 상태 검증 시작")
