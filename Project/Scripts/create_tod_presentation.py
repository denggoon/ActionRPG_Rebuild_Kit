"""카툰 환경 표현을 합성하는 전용 후처리 재질을 만든다."""
import unreal

folder = '/Game/Environment/TOD'
path = folder + '/M_TODPresentation'
material = unreal.load_asset(path)
if not material:
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_TODPresentation', folder, unreal.Material, unreal.MaterialFactoryNew())
edit = unreal.MaterialEditingLibrary
edit.delete_all_material_expressions(material)
material.set_editor_property('material_domain', unreal.MaterialDomain.MD_POST_PROCESS)
material.set_editor_property('blendable_location', unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
material.set_editor_property('blendable_priority', 1000)
scene = edit.create_material_expression(material, unreal.MaterialExpressionSceneTexture, -500, 0)
scene.set_editor_property('scene_texture_id', unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
tint = edit.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -500, 150)
tint.set_editor_property('parameter_name', 'FinalTint')
tint.set_editor_property('default_value', unreal.LinearColor(1, 1, 1, 1))
saturation = edit.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -500, 300)
saturation.set_editor_property('parameter_name', 'Saturation')
saturation.set_editor_property('default_value', 1)
desaturate = edit.create_material_expression(material, unreal.MaterialExpressionDesaturation, -200, 0)
one_minus = edit.create_material_expression(material, unreal.MaterialExpressionOneMinus, -300, 300)
assert edit.connect_material_expressions(saturation, '', one_minus, '')
assert edit.connect_material_expressions(scene, '', desaturate, '')
assert edit.connect_material_expressions(one_minus, '', desaturate, 'Fraction')
multiply = edit.create_material_expression(material, unreal.MaterialExpressionMultiply, 0, 0)
assert edit.connect_material_expressions(desaturate, '', multiply, 'A')
assert edit.connect_material_expressions(tint, '', multiply, 'B')
preserve = edit.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -500, 450)
preserve.set_editor_property('parameter_name', 'FixturePreserve')
preserve.set_editor_property('default_value', 0)
window_preserve = edit.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -500, 500)
window_preserve.set_editor_property('parameter_name', 'WindowPreserve')
window_preserve.set_editor_property('default_value', 0)
stencil = edit.create_material_expression(material, unreal.MaterialExpressionSceneTexture, -500, 600)
stencil.set_editor_property('scene_texture_id', unreal.SceneTextureId.PPI_CUSTOM_STENCIL)
depth = edit.create_material_expression(material, unreal.MaterialExpressionSceneTexture, -500, 750)
depth.set_editor_property('scene_texture_id', unreal.SceneTextureId.PPI_SCENE_DEPTH)
fixture_depth = edit.create_material_expression(material, unreal.MaterialExpressionSceneTexture, -500, 900)
fixture_depth.set_editor_property('scene_texture_id', unreal.SceneTextureId.PPI_CUSTOM_DEPTH)
result = edit.create_material_expression(material, unreal.MaterialExpressionCustom, 350, 0)
result.set_editor_property('description', '점등된 등불·숯의 따뜻한 발광색 유지')
result.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
inputs = []
for name in ('Source', 'Graded', 'Stencil', 'Depth', 'FixtureDepth', 'Preserve', 'Windows'):
    item = unreal.CustomInput()
    item.set_editor_property('input_name', name)
    inputs.append(item)
result.set_editor_property('inputs', inputs)
result.set_editor_property('code', '''
float fixture = abs(Stencil.r - 241.0) < 0.5 ? saturate(Preserve) : 0.0;
float windows = abs(Stencil.r - 242.0) < 0.5 ? saturate(Windows) : 0.0;
float visible = 1.0 - smoothstep(2.0, 6.0, FixtureDepth.r - Depth.r);
return lerp(Graded.rgb, Source.rgb, saturate(fixture + windows) * visible);
''')
for node, name in ((scene,'Source'), (multiply,'Graded'), (stencil,'Stencil'), (depth,'Depth'), (fixture_depth,'FixtureDepth'), (preserve,'Preserve'), (window_preserve,'Windows')):
    assert edit.connect_material_expressions(node, '', result, name)
assert edit.connect_material_property(result, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
edit.recompile_material(material)
assert unreal.EditorAssetLibrary.save_loaded_asset(material)
print('TOD_PRESENTATION_READY', path)
