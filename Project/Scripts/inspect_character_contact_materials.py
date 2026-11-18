"""의상 접촉 보정에 사용할 재질 입력과 기존 WPO 연결을 확인한다."""
import unreal
for path in ['/Game/Ported/TestLevel/M_SeoyoonSurface', '/Game/Ported/TestLevel/StylizedLook/M_UnityCel']:
    material = unreal.load_asset(path)
    node = unreal.MaterialEditingLibrary.get_material_property_input_node(material, unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    unreal.log(path + ' WPO=' + str(node))
unreal.log(str(unreal.CustomInput()))
unreal.log(str(unreal.MaterialExpressionVectorParameter.static_class()))
