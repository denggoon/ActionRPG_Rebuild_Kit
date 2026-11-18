import unreal


asset_path = (
    "/Game/Ported/TestLevel/RunLoopRepair/Seoyoon_RunLoop/"
    "SkeletalMeshes/Seoyoon_RunLoop"
)
mesh = unreal.load_asset(asset_path)
print(f"PERF_MESH_ASSET={mesh}")
if mesh:
    for name in (
        "get_num_lods",
        "get_num_vertices",
        "get_lod_info",
        "get_editor_property",
    ):
        print(f"PERF_API_{name}={hasattr(mesh, name)}")
    if hasattr(mesh, "get_num_lods"):
        count = mesh.get_num_lods()
        print(f"PERF_LOD_COUNT={count}")
        for index in range(count):
            try:
                print(f"PERF_LOD_{index}_VERTICES={mesh.get_num_vertices(index)}")
            except Exception as error:
                print(f"PERF_LOD_{index}_VERTICES_ERROR={error}")
            try:
                info = mesh.get_lod_info(index)
                print(f"PERF_LOD_{index}_SCREEN_SIZE={info.get_editor_property('screen_size')}")
            except Exception as error:
                print(f"PERF_LOD_{index}_INFO_ERROR={error}")
    print(f"PERF_MESH_METHODS={[name for name in dir(mesh) if any(word in name.lower() for word in ('lod', 'vertex', 'reduc'))]}")
    try:
        print(f"PERF_LOD_INFO={mesh.get_editor_property('lod_info')}")
    except Exception as error:
        print(f"PERF_LOD_INFO_ERROR={error}")
    subsystem = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
    print(f"PERF_SUBSYSTEM_METHODS={[name for name in dir(subsystem) if any(word in name.lower() for word in ('lod', 'vertex', 'reduc'))]}")
    try:
        print(f"PERF_SUBSYSTEM_LOD_COUNT={subsystem.get_lod_count(mesh)}")
    except Exception as error:
        print(f"PERF_SUBSYSTEM_LOD_ERROR={error}")
    print(f"PERF_REGENERATE_DOC={subsystem.regenerate_lod.__doc__}")
    print(f"PERF_MESH_REGENERATE_DOC={mesh.regenerate_lod.__doc__}")
    print(f"PERF_SKELETAL_LOD_INFO_PROPERTIES={[name for name in dir(unreal.SkeletalMeshLODInfo) if 'reduction' in name.lower() or 'screen' in name.lower()]}")

blueprint = unreal.load_asset("/Game/Ported/TestLevel/BP_Seoyoon")
print(f"PERF_PLAYER_BLUEPRINT={blueprint}")
if blueprint:
    character = unreal.get_default_object(blueprint.generated_class())
    for component in character.get_components_by_class(unreal.SkeletalMeshComponent):
        print(f"PERF_PLAYER_COMPONENT={component.get_name()}")
        print(f"PERF_PLAYER_MESH={component.get_editor_property('skeletal_mesh_asset')}")
