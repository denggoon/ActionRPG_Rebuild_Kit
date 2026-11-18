"""생성된 LOD를 검증하고 최종 보조 물리 에셋을 저장한다."""
import unreal
import json
from pathlib import Path

root = Path(unreal.Paths.project_dir()).resolve()
report = json.loads((root / "Docs/SecondaryMotion/applied-assets.json").read_text(encoding="utf-8"))
mesh = unreal.load_asset(report["mesh"])
assert mesh
subsystem = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
assert subsystem.get_lod_count(mesh) == 3
report["lod_vertices"] = [subsystem.get_num_verts(mesh, index) for index in range(3)]
assert 0 < report["lod_vertices"][2] < report["lod_vertices"][1] < report["lod_vertices"][0]
original = unreal.load_asset("/Game/Ported/TestLevel/RunLoopRepair/Seoyoon_RunLoop/SkeletalMeshes/Seoyoon_RunLoop")
blueprint = unreal.load_asset(report["animation"])
assert unreal.SecondaryMotionEditorLibrary.configure_secondary_motion(mesh, original, blueprint, report["physics"])
for asset in [mesh, blueprint, unreal.load_asset(report["physics"]), original.get_editor_property("skeleton")]:
    assert unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False)
(root / "Docs/SecondaryMotion/applied-assets.json").write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
unreal.log("SECONDARY_MOTION_FINALIZED " + json.dumps(report))
