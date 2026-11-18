"""MainSet 잎·풀 텍스처를 사용하는 트오세 스타일 재질 인스턴스를 만든다."""

import unreal


source_root = "/Game/StylizedProvencal/Materials"
target_root = "/Game/Ported/MainSet/StylizedLook/Foliage"
assets = unreal.EditorAssetLibrary
editing = unreal.MaterialEditingLibrary
assets.make_directory(target_root)

created = 0
for source_path in assets.list_assets(source_root, recursive=False, include_folder=False):
    name = source_path.rsplit("/", 1)[-1].split(".")[0]
    if not name.startswith(("MI_Grass", "MI_Flora", "MI_Tree_Flora")):
        continue
    source = unreal.load_asset(source_path)
    target_path = f"{target_root}/MI_ToS_{name}"
    if not assets.does_asset_exist(target_path):
        if not assets.duplicate_asset(source_path, target_path):
            raise RuntimeError(f"식생 재질 복사 실패: {name}")
        created += 1
    target = unreal.load_asset(target_path)
    scalar_names = {
        str(item.get_editor_property("parameter_info").get_editor_property("name"))
        for item in source.get_editor_property("scalar_parameter_values")
    }
    tint = unreal.LinearColor(1.0, 1.0, 1.0, 1.0)
    for item in source.get_editor_property("vector_parameter_values"):
        info = item.get_editor_property("parameter_info")
        if str(info.get_editor_property("name")) == "Basecolor Tint":
            tint = item.get_editor_property("parameter_value")
            break

    # 원본의 색 차이는 유지하면서 잎을 푸른 세이지색, 풀을 따뜻한 올리브색으로 분리한다.
    multiplier = (0.88, 1.01, 0.94) if "Flora" in name else (1.00, 0.94, 0.79)
    editing.set_material_instance_vector_parameter_value(
        target, "Basecolor Tint",
        unreal.LinearColor(tint.r * multiplier[0], tint.g * multiplier[1],
                           tint.b * multiplier[2], tint.a),
    )
    for parameter, value in {
        "Normal Intensity": 0.35,
        "Roughness Intensity": 1.0,
        "Specular Intensity": 0.0,
        "Emissive Intensity": 0.25,
    }.items():
        if parameter in scalar_names:
            editing.set_material_instance_scalar_parameter_value(target, parameter, value)
    if name == "MI_GrassField":
        for parameter, value in {
            "Opacity Intensity": 0.58,
            "Basecolor Details": 2400.0,
            "Color 02 Blend Intensity": 48.0,
            "Color 02 Blend Contrast": 0.30,
        }.items():
            if parameter in scalar_names:
                editing.set_material_instance_scalar_parameter_value(target, parameter, value)
    editing.update_material_instance(target)
    if not assets.save_loaded_asset(target):
        raise RuntimeError(f"식생 재질 저장 실패: {name}")

unreal.log(f"TREE_OF_SAVIOR_FOLIAGE_READY created={created}")
