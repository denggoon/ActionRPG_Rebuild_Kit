"""기존 트오세 후처리 인스턴스의 회화적 명암을 갱신한다."""

import unreal


path = "/Game/Ported/MainSet/StylizedLook/MI_MainSet_TreeOfSavior_Toon"
material = unreal.load_asset(path)
if not material:
    raise RuntimeError("트오세 후처리 재질을 찾지 못했습니다")

scalar = {
    "Blend Intensity": 0.62,
    "Contrast": -13.0,
    "Dark Blend Amount": 0.72,
    "Light Blend Amount": 0.83,
}
vector = {
    "Dark Tint": (0.44, 0.56, 0.59),
    "Light Tint": (1.0, 0.87, 0.67),
}
for name, value in scalar.items():
    unreal.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(material, name, value)
for name, rgb in vector.items():
    unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(
        material, name, unreal.LinearColor(*rgb, 0.0)
    )
unreal.MaterialEditingLibrary.update_material_instance(material)
if not unreal.EditorAssetLibrary.save_loaded_asset(material):
    raise RuntimeError("트오세 후처리 재질 저장에 실패했습니다")
unreal.log("TREE_OF_SAVIOR_MATERIAL_REFINED")
