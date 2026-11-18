"""현재 에디터 월드의 식생 인스턴스와 그림자 설정을 읽기 전용으로 점검한다."""

import unreal


unreal.EditorLoadingAndSavingUtils.load_map("/Game/Levels/MainSet_MMO")
world = unreal.EditorLevelLibrary.get_editor_world()
print(f"PERF_WORLD={world.get_path_name() if world else '없음'}")

entries = []
for actor in unreal.EditorLevelLibrary.get_all_level_actors():
    components = actor.get_components_by_class(unreal.InstancedStaticMeshComponent)
    for component in components:
        count = component.get_instance_count()
        if count <= 0:
            continue
        mesh = component.get_editor_property("static_mesh")
        mesh_name = mesh.get_path_name() if mesh else "없음"
        try:
            shadow = component.get_editor_property("cast_shadow")
        except Exception:
            shadow = "확인 불가"
        entries.append((count, actor.get_name(), component.get_name(), mesh_name, shadow))

for count, actor_name, component_name, mesh_name, shadow in sorted(entries, reverse=True)[:50]:
    print(
        f"PERF_INSTANCES={count} ACTOR={actor_name} COMPONENT={component_name} "
        f"MESH={mesh_name} CAST_SHADOW={shadow}"
    )
print(f"PERF_COMPONENTS={len(entries)} PERF_TOTAL_INSTANCES={sum(item[0] for item in entries)}")

registry = unreal.AssetRegistryHelpers.get_asset_registry()
for asset_data in registry.get_assets_by_path("/Game/StylizedProvencal", recursive=True):
    if str(asset_data.asset_class_path.asset_name) != "LandscapeGrassType":
        continue
    grass_type = asset_data.get_asset()
    print(f"PERF_GRASS_TYPE={grass_type.get_path_name()}")
    for grass in grass_type.get_editor_property("grass_varieties"):
        mesh = grass.get_editor_property("grass_mesh")
        try:
            density = grass.get_editor_property("grass_density")
        except Exception:
            density = "확인 불가"
        try:
            start_distance = grass.get_editor_property("start_cull_distance")
            end_distance = grass.get_editor_property("end_cull_distance")
        except Exception:
            start_distance = end_distance = "확인 불가"
        try:
            cast_shadow = grass.get_editor_property("cast_dynamic_shadow")
        except Exception:
            cast_shadow = "확인 불가"
        print(
            f"PERF_GRASS_MESH={mesh.get_path_name() if mesh else '없음'} "
            f"DENSITY={density} CULL={start_distance}-{end_distance} SHADOW={cast_shadow}"
        )

for name in (
    "SM_GrassField_01_a",
    "SM_GrassField_02_a",
    "SM_Tree_02",
    "SM_Tree_03",
):
    mesh = unreal.load_asset(f"/Game/StylizedProvencal/Meshes/{name}")
    if mesh:
        try:
            nanite = mesh.get_editor_property("nanite_settings").get_editor_property("enabled")
        except Exception:
            nanite = "확인 불가"
        try:
            vertices = unreal.EditorStaticMeshLibrary.get_number_verts(mesh, 0)
        except Exception:
            vertices = "확인 불가"
        print(f"PERF_MESH={name} LODS={mesh.get_num_lods()} NANITE={nanite} VERTICES_LOD0={vertices}")
