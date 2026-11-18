"""기존 연결을 유지하고 PC 실루엣의 경계 판정만 갱신한다."""
from pathlib import Path
import unreal
material=unreal.load_asset('/Game/Camera/Occlusion/M_PCVisibility')
assert material
edit=unreal.MaterialEditingLibrary
node=edit.get_material_property_input_node(material,unreal.MaterialProperty.MP_EMISSIVE_COLOR)
assert node and node.get_class()==unreal.MaterialExpressionCustom.static_class()
node.set_editor_property('code', (Path(__file__).parent / 'Shaders/PCVisibility.hlsl').read_text(encoding='utf-8'))
edit.recompile_material(material)
assert unreal.EditorAssetLibrary.save_loaded_asset(material)
print('PC_SILHOUETTE_MATERIAL_READY')
