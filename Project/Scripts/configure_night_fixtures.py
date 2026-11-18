"""명시한 발광 부위에만 전용 재질과 야간 생활 조명을 연결한다."""
import json
import shutil
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir())
definitions = json.loads((root/'Docs/Environment/NightFixtures/fixtures.json').read_text(encoding='utf-8-sig'))
folder = '/Game/Environment/TOD/Fixtures'
edit = unreal.MaterialEditingLibrary
library = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.load_level('/Game/Levels/MainSet14_MMO')
subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
actors = subsystem.get_all_level_actors()
backup = root/'Saved/NightFixtures/MainSet14_MMO_before_fixtures.umap'
if not backup.exists():
    shutil.copy2(root/'Content/Levels/MainSet14_MMO.umap',backup)
controller = next(a for a in actors if a.get_class().get_name()=='TimeOfDayController')
for definition in definitions:
    mask_path = folder+'/T_FixtureMask_'+definition['key']
    task = unreal.AssetImportTask()
    task.set_editor_property('filename',str(root/'Docs/Environment/NightFixtures/Masks'/('T_FixtureMask_'+definition['key']+'.png')))
    task.set_editor_property('destination_path',folder)
    task.set_editor_property('automated',True)
    task.set_editor_property('replace_existing',True)
    task.set_editor_property('save',False)
    tools.import_asset_tasks([task])
    mask = unreal.load_asset(mask_path)
    assert mask
    mask.set_editor_property('srgb',False)
    mask.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_GRAYSCALE)
    assert library.save_loaded_asset(mask)
parent_path = folder+'/M_TODFixture'
parent = unreal.load_asset(parent_path)
if not parent:
    assert library.duplicate_asset('/Game/Backgrounds/MainSet14/MeshyPlugin/Materials/M_MeshyPBR',parent_path)
    parent = unreal.load_asset(parent_path)
    original = edit.get_material_property_input_node(parent,unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    original_pin = edit.get_material_property_input_node_output_name(parent,unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mask = edit.create_material_expression(parent,unreal.MaterialExpressionTextureSampleParameter2D,-1000,2000)
    mask.set_editor_property('parameter_name','FixtureMask')
    mask.set_editor_property('texture',unreal.load_asset(folder+'/T_FixtureMask_StreetLamp'))
    mask.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE)
    tint = edit.create_material_expression(parent,unreal.MaterialExpressionVectorParameter,-1000,2200)
    tint.set_editor_property('parameter_name','FixtureColor')
    tint.set_editor_property('default_value',unreal.LinearColor(1,.4,.08,1))
    strength = edit.create_material_expression(parent,unreal.MaterialExpressionScalarParameter,-1000,2400)
    strength.set_editor_property('parameter_name','FixtureStrength')
    strength.set_editor_property('default_value',7)
    weight = edit.create_material_expression(parent,unreal.MaterialExpressionScalarParameter,-1000,2600)
    weight.set_editor_property('parameter_name','TODNightWeight')
    weight.set_editor_property('default_value',0)
    node = mask
    pin = 'R'
    for value in (tint,strength,weight):
        multiply = edit.create_material_expression(parent,unreal.MaterialExpressionMultiply,-400,2300)
        assert edit.connect_material_expressions(node,pin,multiply,'A')
        assert edit.connect_material_expressions(value,'',multiply,'B')
        node, pin = multiply,''
    if original:
        add = edit.create_material_expression(parent,unreal.MaterialExpressionAdd,0,2100)
        assert edit.connect_material_expressions(original,original_pin,add,'A')
        assert edit.connect_material_expressions(node,pin,add,'B')
        node = add
    assert edit.connect_material_property(node,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.recompile_material(parent)
    assert library.save_loaded_asset(parent)

# 원본 메시를 고치지 않고 같은 형상의 마스크 전용 패스로 유리·숯만 표시한다.
stencil_parent_path = folder+'/M_TODFixtureStencil'
stencil_parent = unreal.load_asset(stencil_parent_path)
if not stencil_parent:
    stencil_parent = tools.create_asset('M_TODFixtureStencil',folder,unreal.Material,unreal.MaterialFactoryNew())
    stencil_parent.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED)
    stencil_parent.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    stencil_parent.set_editor_property('opacity_mask_clip_value',0.05)
    mask_node = edit.create_material_expression(stencil_parent,unreal.MaterialExpressionTextureSampleParameter2D,-200,0)
    mask_node.set_editor_property('parameter_name','FixtureMask')
    mask_node.set_editor_property('texture',unreal.load_asset(folder+'/T_FixtureMask_StreetLamp'))
    mask_node.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE)
    assert edit.connect_material_property(mask_node,'R',unreal.MaterialProperty.MP_OPACITY_MASK)
    edit.recompile_material(stencil_parent)
    assert library.save_loaded_asset(stencil_parent)

lights = []
meshes = []
house_meshes = []
report = []
for definition in definitions:
    key = definition['key']
    mask_path = folder+'/T_FixtureMask_'+key
    mask = unreal.load_asset(mask_path)
    assert mask
    instance_path = folder+'/MI_TODFixture_'+key
    instance = unreal.load_asset(instance_path)
    if not instance:
        source_mesh = next(m.get_editor_property('static_mesh') for a in actors for m in a.get_components_by_class(unreal.StaticMeshComponent) if m.get_editor_property('static_mesh') and m.get_editor_property('static_mesh').get_name()==definition['mesh'])
        original = source_mesh.get_editor_property('static_materials')[0].material_interface
        assert library.duplicate_asset(original.get_path_name(),instance_path)
        instance = unreal.load_asset(instance_path)
    edit.set_material_instance_parent(instance,parent)
    edit.update_material_instance(instance)
    # UE 5.8의 매개변수 설정 함수는 성공해도 false를 반환하므로 저장 값을 검사한다.
    edit.set_material_instance_texture_parameter_value(instance,'FixtureMask',mask)
    edit.set_material_instance_vector_parameter_value(instance,'FixtureColor',unreal.LinearColor(*definition['color'],1))
    edit.set_material_instance_scalar_parameter_value(instance,'FixtureStrength',definition['emission'])
    assert edit.get_material_instance_texture_parameter_value(instance,'FixtureMask')==mask
    assert abs(edit.get_material_instance_scalar_parameter_value(instance,'FixtureStrength')-definition['emission'])<0.0001
    assert library.save_loaded_asset(instance)
    stencil_instance_path = folder+'/MI_TODFixtureStencil_'+key
    stencil_instance = unreal.load_asset(stencil_instance_path)
    if not stencil_instance:
        stencil_instance = tools.create_asset('MI_TODFixtureStencil_'+key,folder,unreal.MaterialInstanceConstant,unreal.MaterialInstanceConstantFactoryNew())
    edit.set_material_instance_parent(stencil_instance,stencil_parent)
    edit.set_material_instance_texture_parameter_value(stencil_instance,'FixtureMask',mask)
    assert edit.get_material_instance_texture_parameter_value(stencil_instance,'FixtureMask')==mask
    assert library.save_loaded_asset(stencil_instance)
    for actor in actors:
        # 원점의 임포트 견본에는 게임용 조명을 생성하지 않는다.
        if actor.get_actor_location().length()<1 or actor.actor_has_tag('TODFixtureStencil'):
            continue
        for mesh in actor.get_components_by_class(unreal.StaticMeshComponent):
            asset = mesh.get_editor_property('static_mesh')
            if not asset or asset.get_name()!=definition['mesh']:
                continue
            mesh.set_material(0,instance)
            mesh.set_editor_property('render_custom_depth',False)
            stencil_label = f'TOD_Stencil_{actor.get_name()}'
            stencil_actor = next((a for a in actors if a.get_actor_label()==stencil_label),None)
            is_window = definition.get('kind')=='window'
            if key == 'Brazier':
                tags = list(actor.get_editor_property('tags'))
                if 'TODBrazier' not in [str(t) for t in tags]:
                    tags.append('TODBrazier')
                actor.set_editor_property('tags', tags)
            if not stencil_actor:
                stencil_actor = subsystem.spawn_actor_from_class(unreal.StaticMeshActor,actor.get_actor_location())
            stencil_actor.set_actor_label(stencil_label)
            stencil_actor.set_editor_property('tags',['TODFixtureStencil'])
            stencil_mesh = stencil_actor.get_component_by_class(unreal.StaticMeshComponent)
            stencil_mesh.set_static_mesh(asset)
            stencil_mesh.set_world_transform(mesh.get_world_transform(),False,False)
            stencil_mesh.set_material(0,stencil_instance)
            stencil_mesh.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
            stencil_mesh.set_editor_property('render_in_main_pass',False)
            stencil_mesh.set_editor_property('render_in_depth_pass',False)
            stencil_mesh.set_editor_property('cast_shadow',False)
            stencil_mesh.set_editor_property('visible_in_ray_tracing',False)
            stencil_mesh.set_editor_property('affect_distance_field_lighting',False)
            stencil_mesh.set_editor_property('affect_dynamic_indirect_lighting',False)
            stencil_mesh.set_editor_property('render_custom_depth',True)
            stencil_mesh.set_editor_property('custom_depth_stencil_value',242 if is_window else 241)
            if is_window:
                house_meshes.append(mesh)
                tags = list(actor.get_editor_property('tags'))
                if 'TODHouseWindows' not in [str(t) for t in tags]:
                    tags.append('TODHouseWindows')
                actor.set_editor_property('tags',tags)
            else:
                meshes.append(mesh)
            for index, position in enumerate(definition['light_positions_cm']):
                label = f'TOD_Fixture_{key}_{actor.get_name()}_{index}'
                location = unreal.MathLibrary.transform_location(mesh.get_world_transform(),unreal.Vector(*position))
                light_actor = next((a for a in actors if a.get_actor_label()==label),None)
                if not light_actor:
                    light_actor = subsystem.spawn_actor_from_class(unreal.PointLight,location)
                light_actor.set_actor_label(label)
                light_actor.set_actor_location(location,False,False)
                light_actor.set_actor_rotation(mesh.get_world_transform().rotation.rotator(),False)
                light_actor.set_editor_property('tags',['TODFixture',key])
                light = light_actor.get_component_by_class(unreal.PointLightComponent)
                light.set_mobility(unreal.ComponentMobility.MOVABLE)
                light.set_editor_property('intensity_units',unreal.LightUnits.LUMENS)
                light.set_editor_property('intensity',float(definition['power']))
                light.set_editor_property('attenuation_radius',float(definition['radius']))
                # 유리도 불투명 메시이므로 내부 전구의 그림자로 빛이 완전히 막히지 않게 한다.
                light.set_editor_property('cast_shadows',False)
                light.set_editor_property('source_radius',4.0)
                light.set_light_color(unreal.LinearColor(*definition['color'],1))
                lights.append(light_actor)
                report.append({'key':key,'owner':actor.get_actor_label(),'light':label,'location':[location.x,location.y,location.z],'material':instance_path})

# 화로 받침 안에 배치된 풀과 꽃만 제거한다. 나무 등 큰 식물은 유지한다.
cleared_instances = 0
for brazier in [a for a in actors if a.actor_has_tag('TODBrazier')]:
    base = brazier.get_actor_location()
    component = brazier.get_component_by_class(unreal.StaticMeshComponent)
    minimum, maximum = component.get_local_bounds()
    radius = max(abs(minimum.x), abs(minimum.y), abs(maximum.x), abs(maximum.y)) * brazier.get_actor_scale3d().x + 35
    for foliage in actors:
        for instances in foliage.get_components_by_class(unreal.InstancedStaticMeshComponent):
            asset = instances.get_editor_property('static_mesh')
            if not asset or asset.get_bounds().box_extent.z > 125:
                continue
            if not any(word in asset.get_name().lower() for word in ('grass','flower','fern','bush','plant','weed')):
                continue
            indices = []
            for index in range(instances.get_instance_count()):
                position = instances.get_instance_transform(index, world_space=True).translation
                if abs(position.x-base.x) < radius and abs(position.y-base.y) < radius and abs(position.z-base.z) < 250:
                    indices.append(index)
            if indices:
                assert instances.remove_instances(indices)
                cleared_instances += len(indices)
print('BRAZIER_CLEARED_PLACED_PLANTS',cleared_instances)

# 이전의 바운딩 박스 기준 자동 광원을 정확한 등불 위치의 조명으로 교체한다.
for actor in actors:
    if actor.get_actor_label().startswith('TOD_Lamp_'):
        assert subsystem.destroy_actor(actor)
existing = [a for a in controller.get_editor_property('_nightLights') if a and not a.get_actor_label().startswith(('TOD_Lamp_','TOD_Fixture_'))]
controller.set_editor_property('_nightLights',existing+lights)
controller.set_editor_property('_nightWindows',meshes)
controller.set_editor_property('_houseWindows',house_meshes)
assert len(lights)==9 and len(meshes)==8, (len(lights),len(meshes))
assert len(house_meshes)==1, len(house_meshes)
assert level.save_current_level()
(root/'Docs/Environment/NightFixtures/level_binding.json').write_text(json.dumps({'lights':len(lights),'emissive_meshes':len(meshes),'house_meshes':len(house_meshes),'house_panes':14,'fixtures':report},ensure_ascii=False,indent=2),encoding='utf-8')
print('NIGHT_FIXTURES_CONFIGURED',len(lights),len(meshes))
