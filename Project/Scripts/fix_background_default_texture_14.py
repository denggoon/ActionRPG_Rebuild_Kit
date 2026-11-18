"""편입 재질의 검정 기본 텍스처를 독립시켜 엔진 텍스처 식별자 충돌을 피한다."""
import unreal

root = '/Game/Backgrounds/MainSet14/MeshyPlugin'
assets = unreal.EditorAssetLibrary
texture_path = root+'/Textures/T_BlackDefault'
if not assets.does_asset_exist(texture_path):
    assert assets.duplicate_asset('/Engine/EngineResources/Black',texture_path)
texture = unreal.load_asset(texture_path)
texture.set_editor_property('never_stream',True)
assert assets.save_loaded_asset(texture)
registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
options = unreal.AssetRegistryDependencyOptions(True,True,True,True,False)
references = [str(p) for p in registry.get_referencers('/Engine/EngineResources/Black',options)]
print('BLACK_REFERENCERS',references)
changed = 0
for path in references:
    if not path.startswith('/Game/Backgrounds/MainSet14/'):
        continue
    material = unreal.load_asset(path)
    if isinstance(material,unreal.Material):
        for expression in unreal.MaterialEditingLibrary.get_material_expressions(material):
            if isinstance(expression,unreal.MaterialExpressionTextureBase):
                original = expression.get_editor_property('texture')
                print('DEFAULT_TEXTURE',path,expression.get_name(),str(original))
                if original and original.get_path_name().startswith('/Engine/EngineResources/Black.'):
                    expression.set_editor_property('texture',texture)
                    changed += 1
        unreal.MaterialEditingLibrary.recompile_material(material)
        assert assets.save_loaded_asset(material)
    elif isinstance(material,unreal.MaterialInstanceConstant):
        values = material.get_editor_property('texture_parameter_values')
        for value in values:
            original = value.get_editor_property('parameter_value')
            if original and original.get_path_name().startswith('/Engine/EngineResources/Black.'):
                value.set_editor_property('parameter_value',texture)
                changed += 1
        material.set_editor_property('texture_parameter_values',values)
        unreal.MaterialEditingLibrary.update_material_instance(material)
        assert assets.save_loaded_asset(material)
assert changed > 0, '검정 기본 텍스처 참조가 없습니다'
print('BACKGROUND_DEFAULT_TEXTURE_FIXED',changed)

