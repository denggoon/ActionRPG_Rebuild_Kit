"""기존 잎 마스크와 재질 기능을 보존하며 가림 표시 네 방식을 연결한다."""
import json
import runpy
import shutil
from pathlib import Path

import unreal

root = Path(unreal.Paths.project_dir())
helpers = runpy.run_path(str(root / 'Scripts/configure_camera_occlusion.py'))
edit, assets, expression, custom, connect, configure_fade = (
    helpers[name] for name in ['edit', 'assets', 'expression', 'custom', 'connect', 'configure_fade']
)
opacity = unreal.MaterialProperty.MP_OPACITY_MASK
shader = (root / 'Scripts/Shaders/CameraOcclusionDisplay.hlsl').read_text(encoding='utf-8')


def upgrade(owner):
    configure_fade(owner)
    nodes = edit.get_material_expressions(owner)
    old_mask = next(node for node in nodes if str(node.get_editor_property('desc')) in (
        'CameraOcclusionMaskV1', 'CameraOcclusionMaskV2Coverage'))
    existing = next((node for node in nodes if str(node.get_editor_property('desc')) == 'CameraOcclusionMaskV2'), None)
    if existing:
        existing.set_editor_property('code', shader)
        edit.recompile_material(owner)
        assert assets.save_loaded_asset(owner)
        return
    old_output = edit.get_material_property_input_node(owner, opacity)
    temporal = next(node for node in nodes if isinstance(node, unreal.MaterialExpressionMaterialFunctionCall)
                    and 'DitherTemporalAA' in str(node.get_editor_property('material_function')))
    instance_amount = expression(owner, unreal.MaterialExpressionPerInstanceCustomData, data_index=0)
    inputs = ['Fade','Mode','Radius','MinimumOpacity','FocusX','FocusY','FocusZ','World','Camera','Supported','InstanceAmount','TemporalMask']
    coverage = 'return 1.0 - saturate(Fade * Supported * (Mode >= 4.0 ? InstanceAmount : 1.0)) * (1.0 - saturate(MinimumOpacity));'
    instance_input = unreal.CustomInput()
    instance_input.set_editor_property('input_name', 'InstanceAmount')
    old_mask.set_editor_property('inputs', list(old_mask.get_editor_property('inputs')) + [instance_input])
    old_mask.set_editor_property('code', coverage)
    old_mask.set_editor_property('desc', 'CameraOcclusionMaskV2Coverage')
    connect(instance_amount, old_mask, 'InstanceAmount')
    final = custom(owner, inputs, shader)
    final.set_editor_property('desc', 'CameraOcclusionMaskV2')
    parameters = {str(node.get_editor_property('parameter_name')): node for node in nodes
                  if isinstance(node, unreal.MaterialExpressionScalarParameter)}
    for name in inputs[:7] + ['Supported']:
        connect(parameters['CameraOcclusion' + name], final, name)
    connect(next(node for node in nodes if isinstance(node, unreal.MaterialExpressionWorldPosition)
                 and node in edit.get_inputs_for_material_expression(owner, old_mask)), final, 'World')
    connect(next(node for node in nodes if isinstance(node, unreal.MaterialExpressionCameraPositionWS)
                 and node in edit.get_inputs_for_material_expression(owner, old_mask)), final, 'Camera')
    connect(instance_amount, final, 'InstanceAmount')
    connect(temporal, final, 'TemporalMask')
    if old_output == temporal:
        assert edit.connect_material_property(final, '', opacity)
    else:
        assert isinstance(old_output, unreal.MaterialExpressionMultiply)
        connect(final, old_output, 'B')
    edit.recompile_material(owner)
    assert assets.save_loaded_asset(owner)


common = '/Game/StylizedProvencal/Materials/'
main31 = '/Game/Backgrounds/MainSet31/StylizedProvencal/Materials/'
fixtures = '/Game/Environment/TOD/Fixtures/'
names = ['MM_Master_Default', 'MM_Master_VertexPaint_Wall', 'MM_Master_VertexPaint_Rooftiles']
paths = [prefix + name for prefix in [common, main31] for name in names]
paths += [common + 'MM_Master_RVT_Top', common + 'MM_Master_Flora',
          '/Game/Backgrounds/MainSet14/MeshyPlugin/Materials/M_MeshyPBR',
          '/Game/Backgrounds/MainSet31/MeshyPlugin/Materials/M_MeshyPBR',
          '/Game/Backgrounds/MainSet31/TripoModels/Materials/M_Tripo_PBR_Master',
          fixtures + 'M_TODFixture',
          '/Game/Camera/Occlusion/M_OcclusionTest']
for path in paths:
    owner = unreal.load_asset(path)
    assert owner, path
    relative = Path(path[6:] + '.uasset')
    backup = root / 'Saved/CameraDisplayPrevious' / relative
    if not backup.exists():
        backup.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(root / 'Content' / relative, backup)
    upgrade(owner)

masked_instances = [common + name for name in ['MI_Rock_Cliffs', 'MI_Rock_Walls', 'MI_Rocks_', 'MI_Rock_Walls_2',
                                                'MI_House_Walls_VertexPaint']]
masked_instances.append(main31 + 'MI_House_Walls_VertexPaint')
manifest = Path(__file__).with_name('camera_occlusion_mainset31_instances.json')
masked_instances.extend(json.loads(manifest.read_text(encoding='utf-8')))
for path in masked_instances:
    if not assets.does_asset_exist(path):
        continue
    instance = unreal.load_asset(path)
    assert instance and instance.get_base_material().get_path_name().split('.')[0] in paths
    overrides = instance.get_editor_property('base_property_overrides')
    if not overrides.get_editor_property('override_blend_mode') or overrides.get_editor_property('blend_mode') != unreal.BlendMode.BLEND_MASKED:
        # 배경 인스턴스에서 불투명 렌더 경로를 쓰면 부모 그래프의 가림 마스크가 사라진다.
        relative = Path(path[6:] + '.uasset')
        backup = root / 'Saved/CameraDisplayPrevious' / relative
        if not backup.exists():
            backup.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(root / 'Content' / relative, backup)
        overrides.set_editor_property('override_blend_mode', True)
        overrides.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
        instance.set_editor_property('base_property_overrides', overrides)
        edit.update_material_instance(instance)
        assert assets.save_loaded_asset(instance)

report = root / 'Saved/CameraDisplayMaterials.json'
report.write_text(json.dumps(paths, ensure_ascii=False, indent=2), encoding='utf-8')
