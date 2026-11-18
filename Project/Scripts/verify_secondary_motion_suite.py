"""최종 보조 움직임과 기존 이동·공격 기능을 함께 검증한다."""
import unreal
import runpy
import json
import time
from pathlib import Path

root = Path(unreal.Paths.project_dir()).resolve()
phases = [
    ("Scripts/verify_secondary_motion.py", "Docs/SecondaryMotion/play-verification.json"),
    ("Scripts/capture_secondary_motion_detail.py", "Docs/SecondaryMotion/detail-capture-verification.json"),
    ("Scripts/verify_ground_attack_timing_suite.py", "Docs/Combat/ground-timing-suite-verification.json"),
]
secondary_only = globals().get('secondary_only', False)
if secondary_only:
    phases = phases[:2]
state = {"phase": 0, "started": time.time(), "results": [], "waiting": None}
runpy.run_path(str(root / phases[0][0]))

def tick(delta):
    path = root / phases[state["phase"]][1]
    if state["waiting"] is None:
        if not path.exists() or path.stat().st_mtime < state["started"]:
            return
        result = json.loads(path.read_text(encoding="utf-8"))
        checks = result.get("checks", result)
        state["results"].append(checks)
        if (not checks["passed"] and not secondary_only) or state["phase"] == len(phases) - 1:
            unreal.unregister_slate_post_tick_callback(state["handle"])
            report = {"passed": all(item["passed"] for item in state["results"]), "results": state["results"]}
            filename = 'recovery-verification.json' if secondary_only else 'suite-verification.json'
            (root / "Docs/SecondaryMotion" / filename).write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
            unreal.log("SECONDARY_SUITE_COMPLETE " + str(report["passed"]))
            return
        state["waiting"] = time.monotonic()
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if world or time.monotonic() - state["waiting"] < 1.5:
        return
    state["phase"] += 1
    state["started"] = time.time()
    state["waiting"] = None
    runpy.run_path(str(root / phases[state["phase"]][0]))

state["handle"] = unreal.register_slate_post_tick_callback(tick)
