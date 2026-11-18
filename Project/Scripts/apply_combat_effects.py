"""외부 효과 에셋 없이 검 궤적과 충격파·먼지 머티리얼을 구성한다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
editing = unreal.MaterialEditingLibrary
assets = unreal.AssetToolsHelpers.get_asset_tools()
folder = '/Game/Combat/Effects/Materials'

def node(material, cls, **properties):
    expression = editing.create_material_expression(material, cls, 0, 0)
    for key, value in properties.items():
        expression.set_editor_property(key, value)
    return expression

def link(source, target, pin, output=''):
    names = editing.get_material_expression_input_names(target)
    if pin not in names and len(names) == 1:
        pin = names[0]
    assert editing.connect_material_expressions(source, output, target, pin), (target, pin, names)

def material(name, dust=False, radial=False):
    result = unreal.load_asset(folder+'/'+name) or assets.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    editing.delete_all_material_expressions(result)
    result.set_editor_property('two_sided', True)
    result.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    result.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT if dust else unreal.BlendMode.BLEND_ADDITIVE)
    color = node(result, unreal.MaterialExpressionVertexColor)
    emissive = node(result, unreal.MaterialExpressionMultiply, const_b=.85 if dust else 3.5)
    link(color, emissive, 'A')
    editing.connect_material_property(emissive, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    uv = node(result, unreal.MaterialExpressionTextureCoordinate)
    opacity = node(result, unreal.MaterialExpressionMultiply)
    link(color, opacity, 'A', 'A')
    if dust or radial:
        center = node(result, unreal.MaterialExpressionSubtract, const_b=.5)
        link(uv, center, 'A')
        length = node(result, unreal.MaterialExpressionLength)
        link(center, length, 'V')
        radius = node(result, unreal.MaterialExpressionMultiply, const_b=2)
        link(length, radius, 'A')
        inverse = node(result, unreal.MaterialExpressionOneMinus)
        link(radius, inverse, 'Input')
        clamp = node(result, unreal.MaterialExpressionSaturate)
        link(inverse, clamp, 'Input')
        soften = node(result, unreal.MaterialExpressionPower, const_exponent=1.5)
        link(clamp, soften, 'Base')
        link(soften, opacity, 'B')
    else:
        mask = node(result, unreal.MaterialExpressionComponentMask, r=False, g=True, b=False, a=False)
        link(uv, mask, 'Input')
        wave = node(result, unreal.MaterialExpressionSine, period=2)
        link(mask, wave, 'Input')
        link(wave, opacity, 'B')
    editing.connect_material_property(opacity, '', unreal.MaterialProperty.MP_OPACITY)
    editing.layout_material_expressions(result)
    editing.recompile_material(result)
    assert unreal.EditorAssetLibrary.save_loaded_asset(result, False)
    return result

glow = material('M_CombatGlow')
dust = material('M_CombatDust', True)
impact = material('M_CombatImpact', radial=True)
settings = unreal.load_asset('/Game/Characters/Seoyoon/Combat/DA_SeoyoonAttacks')
assert settings
settings.set_editor_property('_attackGlowMaterial', glow)
settings.set_editor_property('_attackDustMaterial', dust)
settings.set_editor_property('_attackImpactMaterial', impact)
settings.set_editor_property('_groundImpactForwardOffset', 65.0)
stages = list(settings.get_editor_property('_stages'))
windows = [(0.22, .79), (.27, .85), (.26, .58)]
for index, (start, end) in enumerate(windows):
    stage = stages[index]
    stage.set_editor_property('_trailStart', start)
    stage.set_editor_property('_trailEnd', end)
    stages[index] = stage
settings.set_editor_property('_stages', stages)
assert unreal.EditorAssetLibrary.save_loaded_asset(settings, False)
(root/'Docs/Combat/effects-applied.json').write_text(json.dumps({
    'glow': glow.get_path_name(), 'dust': dust.get_path_name(), 'impact': impact.get_path_name(), 'ground_windows': windows,
    'trail_lifetime_seconds': .10, 'impact_lifetime_seconds': .65,
    'air_impact_trigger': '실제 착지',
    'maximum_trail_samples': 24, 'maximum_concurrent_impacts': 4
}, ensure_ascii=False, indent=2), encoding='utf-8')
unreal.log('COMBAT_EFFECTS_APPLIED_OK')
