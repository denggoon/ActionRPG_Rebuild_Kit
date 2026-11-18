"""주목 이동과 방향별 퀵스텝을 기존 골격·ABP에 연결한다."""
import json
import math
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
folder = '/Game/Characters/Seoyoon/Targeting'
assets = unreal.AssetToolsHelpers.get_asset_tools()
source_mesh = unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Source/SK_MixamoFemale')
baseline = json.loads((root/'Docs/Porting/SeoyoonLocomotion/baseline.json').read_text(encoding='utf-8'))
target_mesh = unreal.load_asset(baseline['mesh'])
retargeter = unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/RTG_MixamoToSeoyoon')
unreal.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')
definitions = [
    ('Standing Walk Back.fbx', 'WalkBack'),
    ('Female Basic Locomotion Pack/left strafe walk.fbx', 'WalkLeft'),
    ('Female Basic Locomotion Pack/right strafe walk.fbx', 'WalkRight'),
    ('Standing Dodge Forward.fbx', 'StepForward'),
    ('Standing Dodge Backward.fbx', 'StepBackward'),
    ('Standing Dodge Left.fbx', 'StepLeft'),
    ('Standing Dodge Right.fbx', 'StepRight')]
sources = []
for filename, name in definitions:
    clip = unreal.load_asset(folder+'/Source/A_Mixamo_'+name)
    if not clip:
        options = unreal.FbxImportUI()
        options.automated_import_should_detect_type = False
        options.import_mesh = False
        options.import_as_skeletal = True
        options.import_animations = True
        options.import_materials = False
        options.import_textures = False
        options.mesh_type_to_import = unreal.FBXImportType.FBXIT_ANIMATION
        options.original_import_type = options.mesh_type_to_import
        options.skeleton = source_mesh.skeleton
        options.anim_sequence_import_data.set_editor_property('animation_length', unreal.FBXAnimationLengthImportType.FBXALIT_ANIMATED_KEY)
        options.anim_sequence_import_data.set_editor_property('use_default_sample_rate', True)
        options.anim_sequence_import_data.set_editor_property('snap_to_closest_frame_boundary', True)
        task = unreal.AssetImportTask()
        task.filename = str(root.parent/filename)
        task.destination_path = folder+'/Source'
        task.destination_name = 'A_Mixamo_'+name
        task.automated = True
        task.save = True
        task.options = options
        task.factory = unreal.FbxFactory()
        assets.import_asset_tasks([task])
        clip = unreal.load_asset(folder+'/Source/A_Mixamo_'+name)
    assert clip, filename
    sources.append(clip)
inputs = unreal.IKRetargetBatchOperationInputs()
inputs.assets_to_retarget = [unreal.EditorAssetLibrary.find_asset_data(clip.get_path_name()) for clip in sources]
inputs.source_mesh = source_mesh
inputs.target_mesh = target_mesh
inputs.ik_retarget_asset = retargeter
inputs.target_path = folder+'/Retargeted'
inputs.search = 'A_Mixamo_'
inputs.replace = 'A_Seoyoon_'
inputs.overwrite_existing_files = True
inputs.include_referenced_assets = False
unreal.IKRetargetBatchOperation.run_batch_retarget(inputs)
profile = json.loads((root/'Scripts/AnimationProfiles/Seoyoon.json').read_text(encoding='utf-8'))
posture = unreal.AnimationPostureSettings()
for field, value in profile['posture'].items():
    words = field.split('_')
    posture.set_editor_property('_'+words[0]+''.join(word.capitalize() for word in words[1:]), value)
blueprint = unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
defaults = unreal.get_default_object(blueprint.generated_class())
dodge = defaults.get_component_by_class(unreal.CharacterDodgeComponent)
targeting = defaults.get_component_by_class(unreal.CharacterTargetingComponent)
assert dodge and targeting
report = []
montages = []
for index, (_, name) in enumerate(definitions):
    source = unreal.load_asset(folder+'/Retargeted/A_Seoyoon_'+name)
    assert source
    length = source.sequence_length
    start, end = 0.0, length
    rate = 1.0
    if name.startswith('Step'):
        # 30fps 원본에서 실제 이동 구간을 찾고 앞뒤 자세 연결 여유를 보존한다.
        samples = []
        count = max(2, round(length*30))
        for frame in range(count+1):
            pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(sources[index], length*frame/count, unreal.AnimPoseEvaluationOptions())
            point = unreal.AnimPoseExtensions.get_bone_pose(pose, 'Hips', unreal.AnimPoseSpaces.WORLD).translation
            samples.append((point.x, point.y))
        speeds = [math.dist(samples[i], samples[i-1]) for i in range(1, len(samples))]
        if max(speeds) > 0.5:
            moving = [i for i, speed in enumerate(speeds) if speed > max(speeds)*0.12]
            start = max(0.0, length*moving[0]/count-0.08)
            end = min(length, length*(moving[-1]+1)/count+0.16)
        rate = (end-start)/0.48
    path = folder+'/Animations/A_Seoyoon_'+name
    assert unreal.LocomotionAnimationEditorLibrary.bake_in_place_clip(source, path, start, end, rate, False, name.startswith('Step'))
    clip = unreal.load_asset(path)
    if name.startswith('Walk'):
        assert unreal.AnimationPostureBaker.bake_posture(clip, posture)
    else:
        montage_path = folder+'/Montages/AM_Seoyoon_'+name
        assert unreal.CharacterCombatEditorLibrary.build_attack_montage(clip, montage_path)
        montage = unreal.load_asset(montage_path)
        blend = montage.get_editor_property('blend_in')
        blend.set_editor_property('blend_time', 0.06)
        montage.set_editor_property('blend_in', blend)
        montage.set_editor_property('blend_mode_in', unreal.MontageBlendMode.INERTIALIZATION)
        unreal.EditorAssetLibrary.save_loaded_asset(montage, False)
        montages.append(montage)
    unreal.EditorAssetLibrary.save_loaded_asset(clip, False)
    report.append({'name':name,'source_length':length,'source_range':[start,end],'rate':rate,'length':clip.sequence_length})
dodge.set_editor_property('_quickStepMontages', montages)
settings_path = '/Game/Combat/Targeting/DA_TargetingSettings'
settings = unreal.load_asset(settings_path)
if not settings:
    factory = unreal.DataAssetFactory()
    factory.set_editor_property('data_asset_class', unreal.CharacterTargetingSettings)
    settings = assets.create_asset('DA_TargetingSettings', '/Game/Combat/Targeting', unreal.CharacterTargetingSettings, factory)
targeting.set_editor_property('_settings', settings)
unreal.EditorAssetLibrary.save_loaded_asset(settings, False)
abp = unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/ABP_SeoyoonLocomotion')
clips = [unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_Idle'),
         unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_Walk')]
clips += [unreal.load_asset(folder+'/Animations/A_Seoyoon_'+name) for name in ['WalkBack','WalkLeft','WalkRight']]
assert unreal.TargetingAnimationEditorLibrary.configure_targeting_movement(abp, folder+'/BS_SeoyoonTargeting', clips)
assert unreal.LocomotionAnimationEditorLibrary.ensure_inertialization_node(abp)
unreal.EditorAssetLibrary.save_loaded_asset(abp, False)
unreal.EditorAssetLibrary.save_asset(folder+'/BS_SeoyoonTargeting')
unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
unreal.EditorAssetLibrary.save_loaded_asset(blueprint, False)
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(False, True)
output = root/'Docs/Combat/Targeting'
output.mkdir(parents=True, exist_ok=True)
(output/'animations.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('TARGETING_ASSETS_OK', report)
