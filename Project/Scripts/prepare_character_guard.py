"""원본 대검 모션을 PC 골격에 연결하고 가드 자료를 저장한다."""
import json
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve()
folder='/Game/Characters/Seoyoon/Guard'
assets=unreal.AssetToolsHelpers.get_asset_tools()
source_mesh=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Source/SK_MixamoFemale')
baseline=json.loads((root/'Docs/Porting/SeoyoonLocomotion/baseline.json').read_text(encoding='utf-8'))
target_mesh=unreal.load_asset(baseline['mesh'])
retargeter=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/RTG_MixamoToSeoyoon')
unreal.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
names=['Blocking','Blocking Idle','Walk','Strafe','Kick','Side Kick']
sources=[]
for name in names:
    key=name.replace(' ','')
    path=folder+'/Source/A_Mixamo_Guard'+key
    clip=unreal.load_asset(path)
    if not clip:
        options=unreal.FbxImportUI()
        options.automated_import_should_detect_type=False
        options.import_mesh=False
        options.import_as_skeletal=True
        options.import_animations=True
        options.import_materials=False
        options.import_textures=False
        options.mesh_type_to_import=unreal.FBXImportType.FBXIT_ANIMATION
        options.original_import_type=options.mesh_type_to_import
        options.skeleton=source_mesh.skeleton
        options.anim_sequence_import_data.set_editor_property('animation_length',unreal.FBXAnimationLengthImportType.FBXALIT_ANIMATED_KEY)
        options.anim_sequence_import_data.set_editor_property('use_default_sample_rate',True)
        options.anim_sequence_import_data.set_editor_property('snap_to_closest_frame_boundary',True)
        task=unreal.AssetImportTask()
        task.filename=str(root.parent/'Animations'/('Great Sword '+name+'.fbx'))
        task.destination_path=folder+'/Source'
        task.destination_name='A_Mixamo_Guard'+key
        task.automated=True
        task.save=True
        task.options=options
        task.factory=unreal.FbxFactory()
        assets.import_asset_tasks([task])
        clip=unreal.load_asset(path)
    assert clip,path
    sources.append(clip)
inputs=unreal.IKRetargetBatchOperationInputs()
inputs.assets_to_retarget=[unreal.EditorAssetLibrary.find_asset_data(c.get_path_name()) for c in sources]
inputs.source_mesh=source_mesh
inputs.target_mesh=target_mesh
inputs.ik_retarget_asset=retargeter
inputs.target_path=folder+'/Retargeted'
inputs.search='A_Mixamo_'
inputs.replace='A_Seoyoon_'
inputs.overwrite_existing_files=True
inputs.include_referenced_assets=False
if not all(unreal.EditorAssetLibrary.does_asset_exist(folder+'/Retargeted/A_Seoyoon_Guard'+name.replace(' ','')) for name in names):
    unreal.IKRetargetBatchOperation.run_batch_retarget(inputs)
clips=[]
report=[]
for index,name in enumerate(names):
    key=name.replace(' ','')
    source=unreal.load_asset(folder+'/Retargeted/A_Seoyoon_Guard'+key)
    assert source,key
    path=folder+'/Animations/A_Seoyoon_Guard'+key
    assert unreal.LocomotionAnimationEditorLibrary.bake_in_place_clip(source,path,0,source.sequence_length,1.0,False,False)
    clip=unreal.load_asset(path)
    clips.append(clip)
    row={'name':name,'length':clip.sequence_length,'rate':1.0}
    # 좌우 접촉은 각 클립의 실제 발 높이에서 구한다.
    if index in (2,3):
        count=max(2,round(clip.sequence_length*30))
        contacts=[]
        for foot in ('LeftFoot','RightFoot'):
            values=[]
            for frame in range(count):
                t=clip.sequence_length*frame/count
                pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,t,unreal.AnimPoseEvaluationOptions())
                z=unreal.AnimPoseExtensions.get_bone_pose(pose,foot,unreal.AnimPoseSpaces.WORLD).translation.z
                values.append((z,t))
            contacts.append([min(values)[1]])
        assert unreal.WeatherEditorLibrary.set_water_foot_notifies(path,*contacts)
        row['foot_contacts']=contacts
    unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
    report.append(row)
settings_path='/Game/Combat/Guard/DA_CharacterGuard'
settings=unreal.load_asset(settings_path)
if not settings:
    factory=unreal.DataAssetFactory()
    factory.set_editor_property('data_asset_class',unreal.CharacterGuardSettings)
    settings=assets.create_asset('DA_CharacterGuard','/Game/Combat/Guard',unreal.CharacterGuardSettings,factory)
stages=[]
for index in (4,5):
    key=names[index].replace(' ','')
    path=folder+'/Montages/AM_Seoyoon_Guard'+key
    assert unreal.CharacterCombatEditorLibrary.build_attack_montage(clips[index],path)
    montage=unreal.load_asset(path)
    stage=unreal.GuardKickStage()
    stage.set_editor_property('_montage',montage)
    stage.set_editor_property('_foot','RightFoot' if index==4 else 'LeftFoot')
    stage.set_editor_property('_damage',24 if index==4 else 32)
    stage.set_editor_property('_hitStart',.25 if index==4 else .28)
    stage.set_editor_property('_hitEnd',.57 if index==4 else .65)
    assert unreal.WeatherEditorLibrary.set_water_action_notify(path,montage.sequence_length*(.32 if index==4 else .38))
    unreal.EditorAssetLibrary.save_loaded_asset(montage,False)
    stages.append(stage)
settings.set_editor_property('_kicks',stages)
unreal.EditorAssetLibrary.save_loaded_asset(settings,False)
abp=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/ABP_SeoyoonLocomotion')
back=unreal.load_asset('/Game/Characters/Seoyoon/Targeting/Animations/A_Seoyoon_WalkBack')
assert unreal.GuardAnimationEditorLibrary.configure_guard(abp,folder,[clips[0],clips[1],clips[2],clips[3],back])

unreal.EditorAssetLibrary.save_loaded_asset(abp,False)
for name in ('BS_GuardLower','DT_GuardMirror'):
    unreal.EditorAssetLibrary.save_asset(folder+'/'+name)
blueprint=unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
defaults=unreal.get_default_object(blueprint.generated_class())
guard=defaults.get_component_by_class(unreal.CharacterGuardComponent)
assert guard,'가드 기본 컴포넌트 누락'
guard.set_editor_property('_settings',settings)
unreal.EditorAssetLibrary.save_loaded_asset(blueprint,False)
exec((root/'Scripts/create_gameplay_input_assets.py').read_text(encoding='utf-8'),{'__name__':'__main__'})
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(False,True)
(root/'Docs/Combat/GuardPlan/assets.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('GUARD_ASSETS_OK',report)
