"""훈련 의뢰 데이터와 사용자 제공 대기 모션을 연결한다."""
import json
import math
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
folder = '/Game/Characters/Seoyoon/IdleVariations'
assets = unreal.AssetToolsHelpers.get_asset_tools()
source_mesh = unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Source/SK_MixamoFemale')
baseline = json.loads((root/'Docs/Porting/SeoyoonLocomotion/baseline.json').read_text(encoding='utf-8'))
target_mesh = unreal.load_asset(baseline['mesh'])
retargeter = unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/RTG_MixamoToSeoyoon')
unreal.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')
definitions = [('Dwarf Idle.fbx', 'DwarfIdle'), ('Dwarf Idle (1).fbx', 'DwarfIdleOne'), ('Dwarf Idle (2).fbx', 'DwarfIdleTwo'), ('Happy.fbx', 'Happy'), ('Bashful.fbx', 'Bashful')]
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

blueprint = unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
defaults = unreal.get_default_object(blueprint.generated_class())
idle = defaults.get_component_by_class(unreal.IdleVariationComponent)
quest = defaults.get_component_by_class(unreal.QuestProgressComponent)
assert idle and quest
montages, report = [], []
for _, name in definitions:
    source = unreal.load_asset(folder+'/Retargeted/A_Seoyoon_'+name)
    path = folder+'/Animations/A_Seoyoon_'+name
    assert source
    assert unreal.LocomotionAnimationEditorLibrary.bake_in_place_clip(source, path, 0, source.sequence_length, 1, False, True)
    clip = unreal.load_asset(path)
    settings = unreal.AnimationPostureSettings()
    profile = json.loads((root/'Scripts/AnimationProfiles/Seoyoon.json').read_text(encoding='utf-8'))
    for field in ['neck_bone', 'head_bone', 'face_marker_bone']:
        words = field.split('_')
        settings.set_editor_property('_'+words[0]+''.join(word.capitalize() for word in words[1:]), profile['posture'][field])
    settings.set_editor_property('_neckForwardRatio', 0.25)
    settings.set_editor_property('_gazeMotionScale', 0.6)
    settings.set_editor_property('_headRollMotionScale', 0.5)
    settings.set_editor_property('_minimumGazeDegrees', -45)
    settings.set_editor_property('_maximumGazeDegrees', 45)
    settings.set_editor_property('_neckCorrectionLimitDegrees', 20)
    settings.set_editor_property('_headCorrectionLimitDegrees', 30)
    assert unreal.AnimationPostureBaker.bake_posture(clip, settings)
    montage_path = folder+'/Montages/AM_Seoyoon_'+name
    assert unreal.CharacterCombatEditorLibrary.build_attack_montage(clip, montage_path)
    montage = unreal.load_asset(montage_path)
    # 공격처럼 마지막 자세를 유지하지 않고 끝나면 기본 이동 그래프로 복귀한다.
    montage.set_editor_property('enable_auto_blend_out', True)
    blend_out = montage.get_editor_property('blend_out')
    blend_out.set_editor_property('blend_time', 0.15)
    montage.set_editor_property('blend_out', blend_out)
    blend = montage.get_editor_property('blend_in')
    blend.set_editor_property('blend_time', 0.25)
    montage.set_editor_property('blend_in', blend)
    montage.set_editor_property('blend_mode_in', unreal.MontageBlendMode.INERTIALIZATION)
    unreal.EditorAssetLibrary.save_loaded_asset(clip, False)
    unreal.EditorAssetLibrary.save_loaded_asset(montage, False)
    montages.append(montage)
    report.append({'name':name,'length':clip.sequence_length,'montage':montage.get_path_name()})
idle.set_editor_property('_montages', montages)
idle.set_editor_property('_delay', 20)
path = '/Game/Quests/DA_TrainingBasics'
data = unreal.load_asset(path)
if not data:
    factory = unreal.DataAssetFactory()
    factory.set_editor_property('data_asset_class', unreal.QuestDefinition)
    data = assets.create_asset('DA_TrainingBasics', '/Game/Quests', unreal.QuestDefinition, factory)
goals = []
for kind, title, count in [(unreal.QuestObjectiveKind.COMBO, '3타 콤보 적중', 1), (unreal.QuestObjectiveKind.REAR_HIT, '후방 공격', 3), (unreal.QuestObjectiveKind.QUICK_STEP, '주목 퀵스텝', 1)]:
    goal = unreal.QuestObjectiveDefinition()
    goal.set_editor_property('_kind', kind)
    goal.set_editor_property('_description', title)
    goal.set_editor_property('_required', count)
    goals.append(goal)
data.set_editor_property('_objectives', goals)
quest.set_editor_property('_definition', data)
unreal.EditorAssetLibrary.save_loaded_asset(data, False)
unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
unreal.EditorAssetLibrary.save_loaded_asset(blueprint, False)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
for actor in actors:
    if isinstance(actor, unreal.TrainingDummyActor):
        tags = list(actor.tags)
        if 'TrainingTarget' not in [str(tag) for tag in tags]:
            tags.append('TrainingTarget')
            actor.tags = tags
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
output = root/'Docs/Quests/Training'
output.mkdir(parents=True, exist_ok=True)
(output/'idle-animations.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('QUEST_IDLE_ASSETS_OK', report)
