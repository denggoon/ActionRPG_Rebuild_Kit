"""보조 물리와 화면 크기에 따른 메시 LOD를 갱신한다."""
import unreal
import json
from pathlib import Path

root = Path(unreal.Paths.project_dir()).resolve()
report = json.loads((root / "Docs/SecondaryMotion/applied-assets.json").read_text(encoding="utf-8"))
mesh = unreal.load_asset(report["mesh"])
original = unreal.load_asset("/Game/Ported/TestLevel/RunLoopRepair/Seoyoon_RunLoop/SkeletalMeshes/Seoyoon_RunLoop")
blueprint = unreal.load_asset(report["animation"])
assert unreal.SecondaryMotionEditorLibrary.configure_secondary_motion(mesh, original, blueprint, report["physics"])
subsystem = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
if subsystem.get_lod_count(mesh) < 3:
    assert subsystem.regenerate_lod(mesh, new_lod_count=3)
configure_lods = getattr(unreal.SecondaryMotionEditorLibrary, "configure_performance_lods", None) or getattr(unreal.SecondaryMotionEditorLibrary, "configure_performance_lo_ds")
assert configure_lods(mesh)
assert subsystem.regenerate_lod(mesh, new_lod_count=3)
subsystem = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
report["lod_vertices"] = [subsystem.get_num_verts(mesh, index) for index in range(subsystem.get_lod_count(mesh))]
for asset in [mesh, blueprint, unreal.load_asset(report["physics"]), original.get_editor_property("skeleton")]:
    assert unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False)
(root / "Docs/SecondaryMotion/applied-assets.json").write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
unreal.log("SECONDARY_MOTION_TUNED " + json.dumps(report))
