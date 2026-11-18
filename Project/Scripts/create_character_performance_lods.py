import unreal


source = (
    "/Game/Ported/TestLevel/RunLoopRepair/Seoyoon_RunLoop/"
    "SkeletalMeshes/Seoyoon_RunLoop"
)
target = (
    "/Game/Ported/TestLevel/RunLoopRepair/Seoyoon_RunLoop/"
    "SkeletalMeshes/Seoyoon_RunLoop_Performance"
)
assets = unreal.EditorAssetLibrary
if assets.does_asset_exist(target):
    raise RuntimeError(f"이미 최적화 에셋이 존재합니다: {target}")
mesh = assets.duplicate_asset(source, target)
if not mesh:
    raise RuntimeError(f"스켈레탈 메시 복제 실패: {source}")

subsystem = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
print(f"PERF_SOURCE_LODS={subsystem.get_lod_count(assets.load_asset(source))}")
success = subsystem.regenerate_lod(mesh, new_lod_count=2)
print(f"PERF_GENERATE_SUCCESS={success}")
print(f"PERF_TARGET_LODS={subsystem.get_lod_count(mesh)}")
if not success or subsystem.get_lod_count(mesh) != 2:
    raise RuntimeError("LOD 2단계 생성에 실패했습니다. 새 사본은 확인이 필요합니다.")
if not assets.save_asset(target, only_if_is_dirty=False):
    raise RuntimeError(f"최적화 에셋 저장 실패: {target}")
print(f"PERF_TARGET_ASSET={target}")
