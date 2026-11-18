"""배경 색·명암 입력을 유지하며 가림 마스크와 PC 실루엣 재질을 추가한다."""
import json
import shutil
from pathlib import Path
import unreal

edit = unreal.MaterialEditingLibrary
assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
folder = '/Game/Camera/Occlusion'
root = Path(unreal.Paths.project_dir())
backup = root/'Saved/CameraOcclusionBackups'
backup.mkdir(parents=True, exist_ok=True)

def material(name):
    path = folder+'/'+name
    return unreal.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())

def expression(owner, kind, **properties):
    node = edit.create_material_expression(owner, kind)
    for key, value in properties.items():
        node.set_editor_property(key, value)
    return node

def custom(owner, names, code, vector=False):
    inputs = []
    for name in names:
        entry = unreal.CustomInput()
        entry.set_editor_property('input_name', name)
        inputs.append(entry)
    return expression(owner, unreal.MaterialExpressionCustom, inputs=inputs, code=code,
                      output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3 if vector else unreal.CustomMaterialOutputType.CMOT_FLOAT1)

def connect(source, target, name, output=''):
    assert edit.connect_material_expressions(source, output, target, name), name

def configure_fade(owner):
    if any(node.get_editor_property('desc') in ('CameraOcclusionMaskV1', 'CameraOcclusionMaskV2Coverage') for node in edit.get_material_expressions(owner)):
        return
    if owner.get_editor_property('use_material_attributes'):
        raise RuntimeError('재질 속성 묶음은 별도 연결이 필요합니다: '+owner.get_path_name())
    old = edit.get_material_property_input_node(owner, unreal.MaterialProperty.MP_OPACITY_MASK)
    output = edit.get_material_property_input_node_output_name(owner, unreal.MaterialProperty.MP_OPACITY_MASK)
    parameters = []
    for name, index, default in [('Fade',24,0),('Mode',25,0),('Radius',26,90),('MinimumOpacity',27,.2),('FocusX',28,0),('FocusY',29,0),('FocusZ',30,0)]:
        parameters.append(expression(owner, unreal.MaterialExpressionScalarParameter, parameter_name='CameraOcclusion'+name,
                                     default_value=default, use_custom_primitive_data=True, primitive_data_index=index))
    supported = expression(owner, unreal.MaterialExpressionScalarParameter, parameter_name='CameraOcclusionSupported', default_value=1)
    world = expression(owner, unreal.MaterialExpressionWorldPosition)
    camera = expression(owner, unreal.MaterialExpressionCameraPositionWS)
    mask = custom(owner, ['Fade','Mode','Radius','MinimumOpacity','FocusX','FocusY','FocusZ','World','Camera','Supported'], '''
float3 focus = float3(FocusX, FocusY, FocusZ);
float3 axis = focus - Camera;
float lengthSquared = max(dot(axis, axis), 1.0);
float t = saturate(dot(World - Camera, axis) / lengthSquared);
float distanceToAxis = length(World - (Camera + t * axis));
float localMask = 1.0 - smoothstep(max(1.0, Radius * 0.75), max(2.0, Radius), distanceToAxis);
float region = lerp(1.0, localMask, saturate(Mode));
return 1.0 - saturate(Fade) * saturate(Supported) * region * (1.0 - saturate(MinimumOpacity));
''')
    mask.set_editor_property('desc','CameraOcclusionMaskV1')
    for node,name in zip(parameters,['Fade','Mode','Radius','MinimumOpacity','FocusX','FocusY','FocusZ']):
        connect(node,mask,name)
    connect(world,mask,'World')
    connect(camera,mask,'Camera')
    connect(supported,mask,'Supported')
    dither = expression(owner, unreal.MaterialExpressionMaterialFunctionCall)
    dither.set_material_function(unreal.load_asset('/Engine/Functions/Engine_MaterialFunctions02/Utility/DitherTemporalAA'))
    names = edit.get_material_expression_input_names(dither)
    assert names, '디더 함수 입력 누락'
    connect(mask,dither,names[0])
    final = dither
    if old:
        final = expression(owner,unreal.MaterialExpressionMultiply)
        connect(old,final,'A',output)
        connect(dither,final,'B')
    assert edit.connect_material_property(final,'',unreal.MaterialProperty.MP_OPACITY_MASK)
    owner.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED)
    edit.recompile_material(owner)
    assert assets.save_loaded_asset(owner)

def main():
    masters = [
        '/Game/StylizedProvencal/Materials/MM_Master_Default',
        '/Game/StylizedProvencal/Materials/MM_Master_VertexPaint_Wall',
        '/Game/StylizedProvencal/Materials/MM_Master_VertexPaint_Rooftiles',
        '/Game/Backgrounds/MainSet14/MeshyPlugin/Materials/M_MeshyPBR',
    ]
    for path in masters:
        owner = unreal.load_asset(path)
        assert owner, path
        source = root/'Content'/(path.removeprefix('/Game/')+'.uasset')
        destination = backup/(path.removeprefix('/Game/')+'.uasset')
        if not destination.exists():
            destination.parent.mkdir(parents=True,exist_ok=True)
            shutil.copy2(source,destination)
        configure_fade(owner)

    test = material('M_OcclusionTest')
    if edit.get_num_material_expressions(test) == 0:
        color = expression(test,unreal.MaterialExpressionConstant3Vector,constant=unreal.LinearColor(.3,.12,.04,1))
        edit.connect_material_property(color,'',unreal.MaterialProperty.MP_BASE_COLOR)
    configure_fade(test)

    outline = material('M_PCVisibility')
    edit.delete_all_material_expressions(outline)
    outline.set_editor_property('material_domain',unreal.MaterialDomain.MD_POST_PROCESS)
    outline.set_editor_property('blendable_location',unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
    outline.set_editor_property('blendable_priority',1100)
    nodes = []
    for name,identifier in [('Source',unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0),('Depth',unreal.SceneTextureId.PPI_SCENE_DEPTH),('CustomDepth',unreal.SceneTextureId.PPI_CUSTOM_DEPTH),('Stencil',unreal.SceneTextureId.PPI_CUSTOM_STENCIL)]:
        nodes.append((name,expression(outline,unreal.MaterialExpressionSceneTexture,scene_texture_id=identifier)))
    strength = expression(outline,unreal.MaterialExpressionScalarParameter,parameter_name='Strength',default_value=.65)
    result = custom(outline,['Source','Depth','CustomDepth','Stencil','Strength'], (Path(__file__).parent / 'Shaders/PCVisibility.hlsl').read_text(encoding='utf-8'), True)
    for name,node in nodes:
        connect(node,result,name)
    connect(strength,result,'Strength')
    assert edit.connect_material_property(result,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.recompile_material(outline)
    assert assets.save_loaded_asset(outline)
    print('CAMERA_OCCLUSION_MATERIALS_READY',json.dumps(masters))


if __name__ == '__main__':
    main()
