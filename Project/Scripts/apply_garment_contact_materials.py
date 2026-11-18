"""정점 늘어짐과 시간 누적 잔상을 유발했던 의상 WPO 보정을 제거한다."""
import unreal
library = unreal.MaterialEditingLibrary
for path in ['/Game/Ported/TestLevel/M_SeoyoonSurface', '/Game/Ported/TestLevel/StylizedLook/M_UnityCel']:
    material = unreal.load_asset(path)
    old = library.get_material_property_input_node(material, unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    if old:
        assert old.get_editor_property('desc') == '의상 접촉 표면 보정', '다른 WPO 기능은 유지합니다.'
        library.delete_material_expression(material, old)
    assert library.get_material_property_input_node(material, unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET) is None
    library.recompile_material(material)
    assert unreal.EditorAssetLibrary.save_loaded_asset(material, False)
unreal.log('GARMENT_WPO_REMOVED')
