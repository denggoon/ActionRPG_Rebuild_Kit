"""PIE에서 생성·이동·2단 점프·착지·낙사 복귀를 검증한다."""
import json
from pathlib import Path
import unreal

verification = {"elapsed": 0.0, "samples": [], "events": set(), "origin": None}
verification_report = Path(unreal.Paths.project_dir()).resolve() / "Docs/Porting/TestLevel-play-check.json"


def sample_vector(value):
    return [round(value.x, 3), round(value.y, 3), round(value.z, 3)]


def verify_tick(delta):
    try:
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
        pawn = unreal.GameplayStatics.get_player_character(world, 0) if world else None
        if not pawn:
            raise RuntimeError("PIE 플레이어가 없습니다.")
        verification["elapsed"] += delta
        elapsed = verification["elapsed"]
        position = pawn.get_actor_location()
        movement = pawn.get_editor_property("character_movement")
        verification["samples"].append({"time": round(elapsed, 3), "position": sample_vector(position),
                                         "falling": movement.is_falling(), "jump_count": pawn.get_editor_property("jump_current_count")})
        if elapsed < 1.0:
            verification["origin"] = sample_vector(position)
        elif elapsed < 2.2:
            pawn.add_movement_input(unreal.Vector(0, 1, 0), 1.0, False)
        elif elapsed < 3.0:
            verification["jump_origin"] = position.z
        elif elapsed >= 3.0 and "jump" not in verification["events"]:
            pawn.jump()
            verification["events"].add("jump")
        elif elapsed >= 3.12 and "release1" not in verification["events"]:
            pawn.stop_jumping()
            verification["events"].add("release1")
        elif elapsed >= 3.4 and "double" not in verification["events"]:
            pawn.jump()
            verification["events"].add("double")
        elif elapsed >= 3.52 and "release2" not in verification["events"]:
            pawn.stop_jumping()
            verification["events"].add("release2")
        elif elapsed >= 7.0 and "fall" not in verification["events"]:
            pawn.set_actor_location(unreal.Vector(position.x, position.y, -3000), False, False)
            verification["events"].add("fall")
        if elapsed >= 9.0:
            rows = verification["samples"]
            start = verification["origin"]
            moved = max(abs(row["position"][1] - start[1]) for row in rows if 1 <= row["time"] < 3)
            height = max(row["position"][2] for row in rows if 3 <= row["time"] < 6) - verification["jump_origin"]
            checks = {
                "player_class": pawn.get_class().get_name(),
                "grounded_initially": any(not row["falling"] for row in rows if row["time"] < 1),
                "movement_distance_cm": round(moved, 2),
                "jump_height_cm": round(height, 2),
                "double_jump_count": max(row["jump_count"] for row in rows),
                "landed": any(not row["falling"] for row in rows if 5 < row["time"] < 7),
                "returned_after_fall": abs(position.x - start[0]) < 100 and abs(position.y - start[1]) < 100 and position.z > -500,
                "samples": rows,
                "method": "PIE의 AddMovementInput/Jump 호출; 실제 키·마우스 입력은 별도 수동 검증 대상",
            }
            checks["passed"] = checks["grounded_initially"] and moved > 150 and height > 150 and checks["double_jump_count"] == 2 and checks["landed"] and checks["returned_after_fall"]
            verification_report.write_text(json.dumps(checks, ensure_ascii=False, indent=2), encoding="utf-8")
            unreal.unregister_slate_post_tick_callback(verification["handle"])
            unreal.log("TESTLEVEL_PLAY_CHECK " + str({k: v for k, v in checks.items() if k != "samples"}))
    except Exception as error:
        unreal.unregister_slate_post_tick_callback(verification["handle"])
        verification_report.write_text(json.dumps({"passed": False, "error": str(error)}, ensure_ascii=False, indent=2), encoding="utf-8")
        unreal.log_error(str(error))


verification["handle"] = unreal.register_slate_post_tick_callback(verify_tick)
print("9초 플레이 검증 시작")
