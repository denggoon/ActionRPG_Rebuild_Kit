"""나무 메시 LOD 생성에 필요한 Unreal Python API를 읽기 전용으로 확인한다."""

import unreal


subsystem = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
print(f"TREE_SUBSYSTEM_METHODS={[name for name in dir(subsystem) if 'lod' in name.lower()]}")
print(f"TREE_LIBRARY_METHODS={[name for name in dir(unreal.EditorStaticMeshLibrary) if 'lod' in name.lower()]}")
for name in ("set_lods", "get_lod_count", "get_lod_reduction_settings", "get_lod_build_settings"):
    method = getattr(subsystem, name, None)
    print(f"TREE_SUBSYSTEM_{name.upper()}={method.__doc__ if method else '없음'}")
    method = getattr(unreal.EditorStaticMeshLibrary, name, None)
    print(f"TREE_LIBRARY_{name.upper()}={method.__doc__ if method else '없음'}")

for name in ("StaticMeshReductionOptions", "StaticMeshReductionSettings"):
    obj = getattr(unreal, name, None)
    print(f"TREE_{name.upper()}={obj}")
    if obj:
        print(f"TREE_{name.upper()}_DOC={obj.__doc__}")
        print(f"TREE_{name.upper()}_FIELDS={[field for field in dir(obj) if not field.startswith('_')]}")

for name in ("SM_Tree_01", "SM_Tree_02", "SM_Tree_03"):
    mesh = unreal.load_asset(f"/Game/StylizedProvencal/Meshes/{name}")
    print(f"TREE_MESH={name} ASSET={mesh} LODS={mesh.get_num_lods() if mesh else '없음'}")
    if mesh:
        print(f"TREE_SCREENS={name} {unreal.EditorStaticMeshLibrary.get_lod_screen_sizes(mesh)}")
        for index in range(mesh.get_num_lods()):
            settings = unreal.EditorStaticMeshLibrary.get_lod_reduction_settings(mesh, index)
            print(f"TREE_REDUCTION={name} LOD={index} VALUE={settings}")
