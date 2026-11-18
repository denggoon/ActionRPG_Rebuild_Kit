"""PIE에서 보조 본의 중력·관성·안정성과 공격 모션을 확인한다."""
import unreal
import json
import math
import time
from pathlib import Path

root = Path(unreal.Paths.project_dir()).resolve()
output = root / "Docs/SecondaryMotion"
state = {"waiting": time.monotonic(), "time": 0.0, "events": set(), "rows": [], "captures": set()}

def once(name, condition, action):
    if condition and name not in state["events"]:
        action()
        state["events"].add(name)

def finish(error=None):
    unreal.unregister_slate_post_tick_callback(state["handle"])
    rows = state["rows"]
    checks = {"error": error, "sample_count": len(rows),
              "finite": bool(rows) and all(math.isfinite(v) for row in rows for point in row["bones"].values() for v in point),
              "hair_below_root_idle": any(row["time"] > 2 and row["time"] < 4 and row["bones"]["Hair_1_02"][2] < row["bones"]["Hair_1_Root"][2] - 15 for row in rows),
              "max_segment_length": max((row["segment_length"] for row in rows), default=0.0),
              "mesh_scale": state.get('mesh_scale', 1.0),
              "max_segment_length_model_cm": max((row["segment_length"] / state.get('mesh_scale', 1.0) for row in rows), default=0.0),
              "bounded_chain": bool(rows) and all(row["segment_length"] / state.get('mesh_scale', 1.0) < 35 for row in rows),
              "attack_stages": sorted({row["stage"] for row in rows if row["stage"]}),
              "air_attack": any(row["air_attack"] for row in rows)}
    idle = [row["bones"]["Hair_1_02"] for row in rows if 2 < row["time"] < 4]
    checks["idle_hair_range_cm"] = [max(p[i] for p in idle) - min(p[i] for p in idle) for i in range(3)] if idle else []
    baseline = [row['robe_endpoints'] for row in rows if 2 < row['time'] < 4]
    recovered = [row['robe_endpoints'] for row in rows if 20 < row['time'] < 22]
    displacement = []
    if baseline and recovered:
        for name in baseline[0]:
            initial = [sum(item[name][axis] for item in baseline) / len(baseline) for axis in range(3)]
            final = [sum(item[name][axis] for item in recovered) / len(recovered) for axis in range(3)]
            displacement.append(math.dist(initial, final))
    checks['robe_recovery_difference_cm'] = displacement
    checks['robe_shape_recovers'] = len(displacement) == 4 and max(displacement) < 8
    checks["passed"] = not error and checks["finite"] and checks["hair_below_root_idle"] and checks["bounded_chain"] and checks["attack_stages"] == [1, 2, 3] and checks["air_attack"] and checks['robe_shape_recovers']
    (output / "play-verification.json").write_text(json.dumps({"checks": checks, "samples": rows}, ensure_ascii=False, indent=2), encoding="utf-8")
    unreal.log("SECONDARY_MOTION_CHECK " + str(checks))
    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_request_end_play()

def tick(delta):
    try:
        editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
        pawn = unreal.GameplayStatics.get_player_character(world, 0) if world else None
        if not pawn:
            once("pie", time.monotonic() - state["waiting"] > 3, lambda: editor.editor_request_begin_play())
            return
        movement = pawn.get_editor_property("character_movement")
        if "settled" not in state["events"] and movement.is_falling():
            return
        once("settled", True, lambda: pawn.set_camera_state_for_verification(.60, 0, 22))
        state["time"] += delta
        t = state["time"]
        pawn.set_virtual_movement_input(unreal.Vector2D(0, 1) if 4 < t < 7 else unreal.Vector2D(0, .42) if 7 < t < 9 else unreal.Vector2D())
        once("jump", t > 9.1, lambda: pawn.request_jump())
        once("jump_release", t > 9.2, lambda: pawn.stop_jumping())
        once("jump_second", t > 9.5, lambda: pawn.request_jump())
        once("jump_second_release", t > 9.6, lambda: pawn.stop_jumping())
        once("held", t > 12, lambda: pawn.inject_input_for_verification("LeftMouseButton", True, 1))
        once("held_release", t > 14, lambda: pawn.inject_input_for_verification("LeftMouseButton", False, 0))
        once("air_jump", t > 16, lambda: pawn.request_jump())
        once("air_jump_release", t > 16.1, lambda: pawn.stop_jumping())
        once("air_attack", t > 16.35, lambda: pawn.request_attack())
        combat = pawn.get_component_by_class(unreal.CharacterCombatComponent)
        mesh = pawn.mesh
        # 확대 전과 같은 모델 기준 길이로 관절 안정성을 판정한다.
        state['mesh_scale'] = abs(pawn.get_actor_scale3d().x * mesh.get_editor_property('relative_scale3d').x)
        names = ["Head", "Hair_1_Root", "Hair_1_00", "Hair_1_01", "Hair_1_02", "Robe_L_Back_Root", "Robe_L_Back_00", "Robe_L_Back_01", "Robe_L_Back_02"]
        points = {name: mesh.get_socket_location(name) for name in names}
        pairs = [("Hair_1_00", "Hair_1_01"), ("Hair_1_01", "Hair_1_02"), ("Robe_L_Back_00", "Robe_L_Back_01"), ("Robe_L_Back_01", "Robe_L_Back_02")]
        anchor = points["Head"]
        bones = {name: [point.x - anchor.x, point.y - anchor.y, point.z - anchor.z] for name, point in points.items()}
        phase = str(combat.get_air_attack_phase()).split(".")[-1].split(":")[0]
        robe_endpoints = {}
        for side in ['L', 'R']:
            for section in ['Front', 'Back']:
                name = 'Robe_' + side + '_' + section
                relative = unreal.MathLibrary.inverse_transform_location(mesh.get_socket_transform(name + '_Root'), mesh.get_socket_location(name + '_02'))
                robe_endpoints[name] = [relative.x, relative.y, relative.z]
        state["rows"].append({"time": t, "bones": bones, 'robe_endpoints': robe_endpoints, "segment_length": max(unreal.MathLibrary.vector_distance(points[a], points[b]) for a, b in pairs), "stage": combat.get_attack_stage(), "air_attack": phase != "NONE", "phase": phase})
        for at, label in [(3.5, "idle"), (6.4, "run"), (8.3, "walk"), (9.9, "jump"), (12.7, "combo"), (16.8, "air_strike"), (17.4, "air_landing"), (21, "recovered")]:
            if t > at and label not in state["captures"]:
                unreal.SystemLibrary.execute_console_command(world, "Shot SHOWUI filename=" + str(output / (label + ".png")).replace("\\", "/"))
                state["captures"].add(label)
        if t > 22:
            finish()
    except Exception as error:
        finish(str(error))

state["handle"] = unreal.register_slate_post_tick_callback(tick)
