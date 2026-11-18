"""공격 클립·몽타주·무기·연출 머티리얼을 구성하고 공통 컴포넌트에 연결한다."""
import json
import runpy
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
folder = '/Game/Characters/Seoyoon/Combat'
assets = unreal.AssetToolsHelpers.get_asset_tools()
editing = unreal.MaterialEditingLibrary

def create(name, path, cls, factory):
    return unreal.load_asset(path+'/'+name) or assets.create_asset(name, path, cls, factory)

def node(material, cls, x=0, y=0, **properties):
    result = editing.create_material_expression(material, cls, x, y)
    for key,value in properties.items():
        result.set_editor_property(key,value)
    return result

def link(source, target, pin, output=''):
    assert editing.connect_material_expressions(source, output, target, pin), (source,target,pin)

material_path = '/Game/Combat/Weapons/Materials'
master = create('M_WeaponSummon', material_path, unreal.Material, unreal.MaterialFactoryNew())
editing.delete_all_material_expressions(master)
master.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
master.set_editor_property('two_sided', True)
master.set_editor_property('opacity_mask_clip_value', .001)
base = node(master,unreal.MaterialExpressionVectorParameter,-800,0,parameter_name='BaseColor',default_value=unreal.LinearColor(.65,.72,.8,1))
metal = node(master,unreal.MaterialExpressionScalarParameter,-800,150,parameter_name='Metallic',default_value=.8)
rough = node(master,unreal.MaterialExpressionScalarParameter,-800,250,parameter_name='Roughness',default_value=.3)
visibility = node(master,unreal.MaterialExpressionScalarParameter,-800,400,parameter_name='Visibility',default_value=1)
position = node(master,unreal.MaterialExpressionWorldPosition,-1100,650)
scale = node(master,unreal.MaterialExpressionMultiply,-900,650,const_b=.075)
link(position,scale,'A')
noise = node(master,unreal.MaterialExpressionNoise,-700,650,scale=1,levels=2,quality=1)
link(scale,noise,editing.get_material_expression_input_names(noise)[0])
noise_scale = node(master,unreal.MaterialExpressionMultiply,-500,600,const_b=.98)
link(noise,noise_scale,'A')
bias = node(master,unreal.MaterialExpressionAdd,-300,600,const_b=.01)
link(noise_scale,bias,'A')
mask = node(master,unreal.MaterialExpressionSubtract,-100,400)
link(visibility,mask,'A');link(bias,mask,'B')
flash = node(master,unreal.MaterialExpressionScalarParameter,-800,850,parameter_name='FlashStrength',default_value=0)
color = node(master,unreal.MaterialExpressionVectorParameter,-800,1000,parameter_name='FlashColor',default_value=unreal.LinearColor(1,.65,.18,1))
glow = node(master,unreal.MaterialExpressionScalarParameter,-800,1150,parameter_name='Glow',default_value=0)
emissive = node(master,unreal.MaterialExpressionMultiply,-500,850)
link(flash,emissive,'A');link(color,emissive,'B')
gem_glow = node(master,unreal.MaterialExpressionMultiply,-500,1100)
link(glow,gem_glow,'A');link(base,gem_glow,'B')
total = node(master,unreal.MaterialExpressionAdd,-200,900)
link(emissive,total,'A');link(gem_glow,total,'B')
for source,prop in [(base,unreal.MaterialProperty.MP_BASE_COLOR),(metal,unreal.MaterialProperty.MP_METALLIC),
                    (rough,unreal.MaterialProperty.MP_ROUGHNESS),(mask,unreal.MaterialProperty.MP_OPACITY_MASK),(total,unreal.MaterialProperty.MP_EMISSIVE_COLOR)]:
    assert editing.connect_material_property(source,'',prop)
editing.recompile_material(master)
materials={}
for name,color,metallic,roughness,glow_amount in [('Steel',(.64,.72,.82),.9,.28,0),('Gold',(.68,.39,.10),.8,.32,0),
                                                ('Grip',(.065,.025,.09),.05,.72,0),('Gem',(.3,.06,.55),.4,.22,.5)]:
    instance = create('MI_Greatsword_'+name,material_path,unreal.MaterialInstanceConstant,unreal.MaterialInstanceConstantFactoryNew())
    editing.set_material_instance_parent(instance,master)
    editing.set_material_instance_vector_parameter_value(instance,'BaseColor',unreal.LinearColor(*color,1))
    for key,value in [('Metallic',metallic),('Roughness',roughness),('Glow',glow_amount)]:
        editing.set_material_instance_scalar_parameter_value(instance,key,value)
    materials[name]=instance
spark = create('M_WeaponSpark',material_path,unreal.Material,unreal.MaterialFactoryNew())
editing.delete_all_material_expressions(spark)
spark.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
spark.set_editor_property('used_with_instanced_static_meshes',True)
spark_color=node(spark,unreal.MaterialExpressionConstant3Vector,constant=unreal.LinearColor(12,7,2,1))
editing.connect_material_property(spark_color,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
editing.recompile_material(spark)

weapon_path='/Game/Combat/Weapons/SM_SummonedGreatsword'
weapon=unreal.load_asset(weapon_path)
if not weapon:
    unreal.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.OBJ 0')
    options=unreal.FbxImportUI()
    options.automated_import_should_detect_type=False
    options.import_mesh=True;options.import_as_skeletal=False;options.import_animations=False
    options.import_materials=False;options.import_textures=False
    options.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH
    options.static_mesh_import_data.set_editor_property('combine_meshes',True)
    options.static_mesh_import_data.set_editor_property('auto_generate_collision',False)
    task=unreal.AssetImportTask()
    task.filename=str(root/'Import/Combat/Greatsword.obj')
    task.destination_path='/Game/Combat/Weapons';task.destination_name='SM_SummonedGreatsword'
    task.automated=True;task.save=True;task.options=options;task.factory=unreal.FbxFactory()
    assets.import_asset_tasks([task])
    weapon=unreal.load_asset(weapon_path)
assert weapon,'대검 임포트 실패'
for i,slot in enumerate(weapon.get_editor_property('static_materials')):
    name=str(slot.get_editor_property('imported_material_slot_name'))
    assert name in materials,name
    weapon.set_material(i,materials[name])
profile=json.loads((root/'Scripts/AnimationProfiles/Seoyoon.json').read_text(encoding='utf-8'))
posture=unreal.AnimationPostureSettings()
for field,value in profile['posture'].items():
    words=field.split('_')
    posture.set_editor_property('_'+words[0]+''.join(word.capitalize() for word in words[1:]),value)
stages=[];report=[]
definitions=[('SwordCombo',0,.8,.88,90,.12,.70,.10),
             ('SwordCombo',.8,1.6333333,.88,110,.22,.76,.10),
             ('JumpAttack',.4333333,2.1666667,.83,180,.06,.43,.20)]
for index,(name,start,end,cancel,distance,advance_start,advance_end,blend_time) in enumerate(definitions,1):
    source=unreal.load_asset(folder+'/Retargeted/A_Seoyoon_'+name)
    path=folder+'/Animations/A_Seoyoon_Attack'+str(index)
    assert unreal.LocomotionAnimationEditorLibrary.bake_in_place_clip(source,path,start,end,1,False,False)
    clip=unreal.load_asset(path)
    assert unreal.AnimationPostureBaker.bake_posture(clip,posture)
    montage_path=folder+'/Montages/AM_Seoyoon_Attack'+str(index)
    unreal.CharacterCombatEditorLibrary.build_attack_montage(clip,montage_path)
    montage=unreal.load_asset(montage_path)
    assert montage,montage_path
    blend=montage.get_editor_property('blend_in')
    blend.set_editor_property('blend_time',blend_time)
    montage.set_editor_property('blend_in',blend)
    # 자세 차이가 큰 공격 전환에는 관성 블렌딩을 사용한다.
    montage.set_editor_property('blend_mode_in',unreal.MontageBlendMode.INERTIALIZATION)
    stage=unreal.CharacterAttackStage()
    stage.set_editor_property('_montage',montage)
    stage.set_editor_property('_movementCancelStart',cancel)
    stage.set_editor_property('_weaponAppearAt',.08)
    stage.set_editor_property('_advanceDistance',distance)
    stage.set_editor_property('_advanceStart',advance_start)
    stage.set_editor_property('_advanceEnd',advance_end)
    # 공격 에셋을 다시 생성해도 휘두르기 구간의 연출 설정을 유지한다.
    trail_start,trail_end=[(.22,.79),(.27,.85),(.26,.58)][index-1]
    stage.set_editor_property('_trailStart',trail_start)
    stage.set_editor_property('_trailEnd',trail_end)
    stages.append(stage)
    report.append({'stage':index,'source':source.get_path_name(),'range':[start,end],'clip':path,'montage':montage_path,'cancel_progress':cancel,
                   'advance_cm':distance,'advance_window':[advance_start,advance_end],'blend_in_seconds':blend_time,'blend_mode':'Inertialization'})
attack_set=create('DA_SeoyoonAttacks',folder,unreal.CharacterAttackSet,unreal.DataAssetFactory())
attack_set.set_editor_property('_stages',stages)
attack_set.set_editor_property('_weaponMesh',weapon)
attack_set.set_editor_property('_sparkMesh',unreal.load_asset('/Engine/BasicShapes/Sphere'))
attack_set.set_editor_property('_sparkMaterial',spark)
abp=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/ABP_SeoyoonLocomotion')
assert unreal.CharacterCombatEditorLibrary.ensure_attack_slot(abp)
blueprint=unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
defaults=unreal.get_default_object(blueprint.generated_class())
combat=defaults.get_component_by_class(unreal.CharacterCombatComponent)
assert combat,'기본 공격 컴포넌트 없음'
combat.set_editor_property('_attackSet',attack_set)
unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(False,True)
(root/'Docs/Combat/applied.json').write_text(json.dumps({'stages':report,'weapon':weapon_path,'attack_set':attack_set.get_path_name()},ensure_ascii=False,indent=2),encoding='utf-8')
print('CHARACTER_COMBAT_APPLIED_OK')
runpy.run_path(str(root/'Scripts/tune_ground_attack_timing.py'))

