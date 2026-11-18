"""NPC 전용 골격·모션·ABP를 생성하고 서윤의 여섯 번째 대기를 연결한다."""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
folder='/Game/Characters/NPC/Ambient'
assets=unreal.AssetToolsHelpers.get_asset_tools()
sources=json.loads((root/'Docs/Characters/NPCAnimation/sources.json').read_text(encoding='utf-8'))
unreal.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')

def save(asset):
    assert asset
    unreal.EditorAssetLibrary.save_loaded_asset(asset,False)
    return asset

def import_fbx(filename,name,path,skeleton=None):
    existing=unreal.load_asset(path+'/'+name)
    if existing: return existing
    options=unreal.FbxImportUI()
    options.automated_import_should_detect_type=False
    options.import_mesh=skeleton is None
    options.import_as_skeletal=True
    options.import_animations=skeleton is not None
    options.import_materials=False; options.import_textures=False
    options.mesh_type_to_import=unreal.FBXImportType.FBXIT_ANIMATION if skeleton else unreal.FBXImportType.FBXIT_SKELETAL_MESH
    options.original_import_type=options.mesh_type_to_import
    if skeleton:
        options.skeleton=skeleton
        options.anim_sequence_import_data.set_editor_property('animation_length',unreal.FBXAnimationLengthImportType.FBXALIT_ANIMATED_KEY)
        options.anim_sequence_import_data.set_editor_property('use_default_sample_rate',True)
        options.anim_sequence_import_data.set_editor_property('snap_to_closest_frame_boundary',True)
    else:
        options.skeletal_mesh_import_data.set_editor_property('import_morph_targets',False)
    task=unreal.AssetImportTask(); task.filename=str(filename); task.destination_path=path; task.destination_name=name
    task.automated=True; task.save=True; task.options=options; task.factory=unreal.FbxFactory()
    assets.import_asset_tasks([task])
    return save(unreal.load_asset(path+'/'+name))

source_mesh=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Source/SK_MixamoFemale')
clips={}
for title,filename in [('FemaleIdle','Female Standing Idle'),('MaleIdle','Male Standard Idle'),('Sitting','Sitting'),('Waving','Waving'),('Acknowledging','Acknowledging'),('ArmStretching','Arm Stretching')]:
    clips[title]=import_fbx(root.parent/'Animations'/(filename+'.fbx'),'A_Mixamo_'+title,folder+'/Source',source_mesh.skeleton)

def create(name,cls,factory,path):
    return unreal.load_asset(path+'/'+name) or assets.create_asset(name,path,cls,factory)

def retarget(mesh,role,clip_names,mixamo=True):
    path=folder+'/'+role
    rig=create('IK_'+role,unreal.IKRigDefinition,unreal.IKRigDefinitionFactory(),path)
    control=unreal.IKRigController.get_controller(rig); control.set_skeletal_mesh(mesh); control.set_retarget_root('Hips')
    for chain in list(control.get_retarget_chains()): control.remove_retarget_chain(chain.chain_name)
    chains=[('Spine','Spine' if mixamo else 'Spine02','Spine2' if mixamo else 'Spine'),('Head','Neck' if mixamo else 'neck','Head')]
    for side in ['Left','Right']:
        chains += [(side+'Clavicle',side+'Shoulder',side+'Shoulder'),(side+'Arm',side+'Arm',side+'Hand'),(side+'Leg',side+'UpLeg',side+'Foot'),(side+'Toe',side+'ToeBase',side+'ToeBase')]
    for name,start,end in chains: control.add_retarget_chain(name,start,end,'None')
    save(rig)
    rt=create('RTG_'+role,unreal.IKRetargeter,unreal.IKRetargetFactory(),path)
    rc=unreal.IKRetargeterController.get_controller(rt); rc.remove_all_ops()
    rc.set_ik_rig(unreal.RetargetSourceOrTarget.SOURCE,unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/IK_MixamoFemale'))
    rc.set_ik_rig(unreal.RetargetSourceOrTarget.TARGET,rig)
    rc.set_preview_mesh(unreal.RetargetSourceOrTarget.SOURCE,source_mesh); rc.set_preview_mesh(unreal.RetargetSourceOrTarget.TARGET,mesh)
    rc.add_default_ops(); rc.auto_map_chains(unreal.AutoMapChainType.EXACT,True)
    rc.reset_retarget_pose(rc.get_current_retarget_pose_name(unreal.RetargetSourceOrTarget.TARGET),[],unreal.RetargetSourceOrTarget.TARGET)
    rc.auto_align_all_bones(unreal.RetargetSourceOrTarget.TARGET)
    for index in range(rc.get_num_retarget_ops()):
        if any(word in str(rc.get_op_name(index)).lower() for word in ['ik chains','ik solve','root motion']): rc.set_retarget_op_enabled(index,False)
    save(rt)
    inputs=unreal.IKRetargetBatchOperationInputs()
    inputs.assets_to_retarget=[unreal.EditorAssetLibrary.find_asset_data(clips[name].get_path_name()) for name in clip_names]
    inputs.source_mesh=source_mesh; inputs.target_mesh=mesh; inputs.ik_retarget_asset=rt; inputs.target_path=path+'/Animations'
    inputs.search='A_Mixamo_'; inputs.replace='A_'+role+'_'; inputs.overwrite_existing_files=True; inputs.include_referenced_assets=False
    unreal.IKRetargetBatchOperation.run_batch_retarget(inputs)
    return {name:unreal.load_asset(path+'/Animations/A_'+role+'_'+name) for name in clip_names}

def montage(clip,path):
    assert unreal.CharacterCombatEditorLibrary.build_attack_montage(clip,path)
    result=unreal.load_asset(path); result.set_editor_property('enable_auto_blend_out',True)
    for field,duration in [('blend_in',.3),('blend_out',.4)]:
        duration=min(duration,clip.sequence_length*(.18 if field=='blend_in' else .25))
        value=result.get_editor_property(field); value.set_editor_property('blend_time',duration); value.set_editor_property('blend_option',unreal.AlphaBlendOption.CUBIC); result.set_editor_property(field,value)
    save(result); return result

report={}
for role,definition in sources.items():
    path=folder+'/'+role
    mesh=import_fbx(root/'Import/NPCAnimation'/('SK_'+role+'_Resident.fbx'),'SK_'+role+'_Resident',path)
    original=unreal.load_asset(definition['mesh'])
    materials=list(mesh.materials)
    for index,material in enumerate(original.static_materials):
        if index<len(materials): materials[index].set_editor_property('material_interface',material.material_interface)
    mesh.materials=materials; save(mesh)
    idle_name='Sitting' if role=='Child' else ('FemaleIdle' if role=='Market' else 'MaleIdle')
    names=[idle_name] if role=='Child' else [idle_name,'Waving','Acknowledging']
    animations=retarget(mesh,role,names)
    idle=animations[idle_name]; assert idle
    bp_path=path+'/ABP_'+role+'_Ambient'
    previous=unreal.load_asset(bp_path)
    if previous: previous.set_editor_property('target_skeleton',mesh.skeleton)
    assert unreal.AmbientNpcEditorLibrary.build_idle_blueprint(idle,bp_path)
    save(unreal.load_asset(bp_path))
    greetings=[montage(animations[name],path+'/AM_'+role+'_'+name).get_path_name() for name in names[1:]]
    reference=unreal.AnimPoseExtensions.get_reference_pose(mesh.skeleton)
    bones={}
    for name in ['Hips','Head','LeftHand','RightHand','LeftFoot','RightFoot']:
        b=unreal.AnimPoseExtensions.get_bone_pose(reference,name,unreal.AnimPoseSpaces.WORLD)
        bones[name]=list(b.translation.to_tuple())
    samples={}
    for name,clip in animations.items():
        samples[name]=[]
        for t in [0,clip.sequence_length*.5,clip.sequence_length-.05]:
            pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,t,unreal.AnimPoseEvaluationOptions())
            samples[name].append({bone:list(unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD).translation.to_tuple()) for bone in bones})
        unreal.GLTFExporter.export_to_gltf(clip,str(root/'Import/NPCAnimation'/(role+'_'+name+'.glb')),unreal.GLTFExportOptions(),set())
    report[role]={'mesh':mesh.get_path_name(),'blueprint':bp_path,'greetings':greetings,'idle':idle.get_path_name(),'reference':bones,'samples':samples}
    print('NPC_ROLE_PREPARED',role)

# 기존 다섯 클립과 몽타주는 그대로 두고 새 동작만 추가한다.
baseline=json.loads((root/'Docs/Porting/SeoyoonLocomotion/baseline.json').read_text(encoding='utf-8'))
target=unreal.load_asset(baseline['mesh'])
inputs=unreal.IKRetargetBatchOperationInputs(); inputs.assets_to_retarget=[unreal.EditorAssetLibrary.find_asset_data(clips['ArmStretching'].get_path_name())]
inputs.source_mesh=source_mesh; inputs.target_mesh=target; inputs.ik_retarget_asset=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/RTG_MixamoToSeoyoon')
inputs.target_path='/Game/Characters/Seoyoon/IdleVariations/Retargeted'; inputs.search='A_Mixamo_'; inputs.replace='A_Seoyoon_'; inputs.overwrite_existing_files=True; inputs.include_referenced_assets=False
unreal.IKRetargetBatchOperation.run_batch_retarget(inputs)
source=unreal.load_asset(inputs.target_path+'/A_Seoyoon_ArmStretching')
path='/Game/Characters/Seoyoon/IdleVariations/Animations/A_Seoyoon_ArmStretching'
assert unreal.LocomotionAnimationEditorLibrary.bake_in_place_clip(source,path,0,source.sequence_length,1,False,True)
clip=unreal.load_asset(path)
settings=unreal.AnimationPostureSettings(); profile=json.loads((root/'Scripts/AnimationProfiles/Seoyoon.json').read_text(encoding='utf-8'))
for field in ['neck_bone','head_bone','face_marker_bone']:
    words=field.split('_'); settings.set_editor_property('_'+words[0]+''.join(word.capitalize() for word in words[1:]),profile['posture'][field])
for field,value in {'_neckForwardRatio':.25,'_gazeMotionScale':.6,'_headRollMotionScale':.5,'_minimumGazeDegrees':-45,'_maximumGazeDegrees':45,'_neckCorrectionLimitDegrees':20,'_headCorrectionLimitDegrees':30}.items(): settings.set_editor_property(field,value)
assert unreal.AnimationPostureBaker.bake_posture(clip,settings)
assert unreal.LocomotionAnimationEditorLibrary.bake_planted_stance(clip,False)
idle=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_Idle')
assert idle,'서윤 기본 대기 경로 확인 필요'
assert unreal.LocomotionAnimationEditorLibrary.match_idle_boundaries(clip,idle,True,.55)
save(clip)
arm=montage(clip,'/Game/Characters/Seoyoon/IdleVariations/Montages/AM_Seoyoon_ArmStretching')
bp=unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon'); defaults=unreal.get_default_object(bp.generated_class()); component=defaults.get_component_by_class(unreal.IdleVariationComponent)
items=list(component.get_editor_property('_montages')); items=[item for item in items if item!=arm]; assert len(items)==5
component.set_editor_property('_montages',items+[arm]); unreal.BlueprintEditorLibrary.compile_blueprint(bp); save(bp)
report['Seoyoon']={'clip':path,'montage':arm.get_path_name(),'count':6}
(root/'Docs/Characters/NPCAnimation/assets.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(False,True)
print('AMBIENT_NPC_ASSETS_OK')
import runpy
runpy.run_path(str(root/'Scripts/fix_npc_skeletal_materials.py'))
runpy.run_path(str(root/'Scripts/configure_npc_greeting_timing.py'))
