"""MMO에 복사된 나무 메시를 백업한 뒤 원거리 LOD를 추가한다."""

import unreal


source_root = "/Game/StylizedProvencal/Meshes"
backup_root = "/Game/Ported/MainSet/PerformanceBackups"
unreal.EditorAssetLibrary.make_directory(backup_root)

options = unreal.StaticMeshReductionOptions()
options.set_editor_property("auto_compute_lod_screen_size", False)
options.set_editor_property(
    "reduction_settings",
    [
        unreal.StaticMeshReductionSettings(percent_triangles=1.0, screen_size=1.0),
        unreal.StaticMeshReductionSettings(percent_triangles=0.5, screen_size=0.25),
        unreal.StaticMeshReductionSettings(percent_triangles=0.25, screen_size=0.08),
    ],
)

for name in ("SM_Tree_02", "SM_Tree_03"):
    source_path = f"{source_root}/{name}"
    backup_path = f"{backup_root}/{name}_PreLOD"
    mesh = unreal.load_asset(source_path)
    if mesh is None:
        raise RuntimeError(f"나무 에셋을 찾지 못했습니다: {source_path}")
    if mesh.get_num_lods() != 1:
        raise RuntimeError(f"기존 LOD 수가 예상과 다릅니다: {name}={mesh.get_num_lods()}")
    if unreal.EditorAssetLibrary.does_asset_exist(backup_path):
        duplicate = unreal.load_asset(backup_path)
        if duplicate is None or duplicate.get_num_lods() != 1:
            raise RuntimeError(f"기존 백업을 검증할 수 없습니다: {backup_path}")
    else:
        duplicate = unreal.EditorAssetLibrary.duplicate_asset(source_path, backup_path)
        if duplicate is None or not unreal.EditorAssetLibrary.save_asset(backup_path, only_if_is_dirty=False):
            raise RuntimeError(f"백업 저장 실패: {backup_path}")
    print(f"TREE_BACKUP={backup_path} LODS={duplicate.get_num_lods()}")

    count = unreal.EditorStaticMeshLibrary.set_lods(mesh, options)
    if count != 3 or mesh.get_num_lods() != 3:
        raise RuntimeError(f"LOD 생성 수가 예상과 다릅니다: {name}={count}/{mesh.get_num_lods()}")
    if not unreal.EditorAssetLibrary.save_asset(source_path, only_if_is_dirty=False):
        raise RuntimeError(f"나무 에셋 저장 실패: {source_path}")
    print(f"TREE_UPDATED={source_path} LODS={mesh.get_num_lods()}")
