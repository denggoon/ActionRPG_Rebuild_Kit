import unreal


target = (
    "/Game/Ported/TestLevel/RunLoopRepair/Seoyoon_RunLoop/"
    "SkeletalMeshes/Seoyoon_RunLoop_Performance"
)
mesh = unreal.load_asset(target)
if not mesh:
    raise RuntimeError(f"최적화 메시를 찾을 수 없습니다: {target}")

subsystem = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
old_count = subsystem.get_lod_count(mesh)
print(f"PERF_OLD_LODS={old_count}")
if old_count != 2:
    raise RuntimeError(f"예상한 기존 LOD 수 2와 다릅니다: {old_count}")
success = subsystem.regenerate_lod(mesh, new_lod_count=3)
new_count = subsystem.get_lod_count(mesh)
print(f"PERF_GENERATE_SUCCESS={success}")
print(f"PERF_NEW_LODS={new_count}")
if not success or new_count != 3:
    raise RuntimeError("LOD2 생성에 실패했습니다. 기존 에셋 저장은 시도하지 않습니다.")
if not unreal.EditorAssetLibrary.save_asset(target, only_if_is_dirty=False):
    raise RuntimeError(f"최적화 에셋 저장 실패: {target}")
print(f"PERF_TARGET_ASSET={target}")
