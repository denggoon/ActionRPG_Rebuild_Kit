"""원본 베이스 컬러를 불투명 캐릭터 재질로 연결한다."""
import unreal

mesh = unreal.load_asset("/Game/Ported/TestLevel/Seoyoon/Seoyoon/SkeletalMeshes/Seoyoon")
slots = mesh.get_editor_property("materials")
texture = unreal.load_asset("/Game/Ported/TestLevel/Seoyoon/Seoyoon/Textures/texture_0")
if not texture or not texture.get_path_name().startswith("/Game/Ported/"):
    raise RuntimeError("원본 캐릭터 텍스처를 확인하지 못했습니다.")
path = "/Game/Ported/TestLevel/M_SeoyoonSurface"
material = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_SeoyoonSurface", "/Game/Ported/TestLevel", unreal.Material, unreal.MaterialFactoryNew())
unreal.MaterialEditingLibrary.delete_all_material_expressions(material)
material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
material.set_editor_property("two_sided", True)
sample = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionTextureSample, -400, 0)
sample.set_editor_property("texture", texture)
unreal.MaterialEditingLibrary.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
roughness = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionConstant, -400, 200)
roughness.set_editor_property("r", 0.85)
unreal.MaterialEditingLibrary.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
unreal.MaterialEditingLibrary.set_material_usage(material, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
unreal.MaterialEditingLibrary.recompile_material(material)
slot = slots[0]
slot.set_editor_property("material_interface", material)
slots[0] = slot
mesh.set_editor_property("materials", slots)
unreal.EditorAssetLibrary.save_loaded_asset(material)
unreal.EditorAssetLibrary.save_loaded_asset(mesh)
print("불투명 캐릭터 재질 저장", texture.get_path_name())
