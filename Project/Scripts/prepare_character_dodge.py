"""사용자가 제공한 구르기 두 모션을 리타깃하고 기존 공격 슬롯에 연결한다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
folder = '/Game/Characters/Seoyoon/Dodge'
source_mesh = unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Source/SK_MixamoFemale')
target_mesh = unreal.load_asset(json.loads((root / 'Docs/Porting/SeoyoonLocomotion/baseline.json').read_text(encoding='utf-8'))['mesh'])
retargeter = unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/RTG_MixamoToSeoyoon')
unreal.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')
assets = unreal.AssetToolsHelpers.get_asset_tools()
sources = []
for filename, name in [('Quick Roll To Run.fbx', 'QuickRoll'), ('Run To Rolling.fbx', 'MovingRoll')]:
    path = folder + '/Source/A_Mixamo_' + name
    clip = unreal.load_asset(path)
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
        task.filename = str(root.parent / filename)
        task.destination_path = folder + '/Source'
        task.destination_name = 'A_Mixamo_' + name
        task.automated = True
        task.save = True
        task.options = options
        task.factory = unreal.FbxFactory()
        assets.import_asset_tasks([task])
        clip = unreal.load_asset(path)
    assert clip, filename
    sources.append(clip)
inputs = unreal.IKRetargetBatchOperationInputs()
inputs.assets_to_retarget = [unreal.EditorAssetLibrary.find_asset_data(clip.get_path_name()) for clip in sources]
inputs.source_mesh = source_mesh
inputs.target_mesh = target_mesh
inputs.ik_retarget_asset = retargeter
inputs.target_path = folder + '/Retargeted'
inputs.search = 'A_Mixamo_'
inputs.replace = 'A_Seoyoon_'
inputs.overwrite_existing_files = True
inputs.include_referenced_assets = False
unreal.IKRetargetBatchOperation.run_batch_retarget(inputs)
blueprint = unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
defaults = unreal.get_default_object(blueprint.generated_class())
dodge = defaults.get_component_by_class(unreal.CharacterDodgeComponent)
assert dodge
report = []
for name, start, end, rate, field in [('QuickRoll', 0, 1.4, 1.6, '_standingMontage'), ('MovingRoll', 0.3, 2.433333, 2.4, '_movingMontage')]:
    source = unreal.load_asset(folder + '/Retargeted/A_Seoyoon_' + name)
    path = folder + '/Animations/A_Seoyoon_' + name
    assert unreal.LocomotionAnimationEditorLibrary.bake_in_place_clip(source, path, start, min(end, source.sequence_length), rate, False, True)
    clip = unreal.load_asset(path)
    # 구르기는 골반·척추·머리가 함께 회전하므로 수직 목 보정을 적용하지 않는다.
    unreal.CharacterCombatEditorLibrary.build_attack_montage(clip, folder + '/Montages/AM_Seoyoon_' + name)
    montage = unreal.load_asset(folder + '/Montages/AM_Seoyoon_' + name)
    blend = montage.get_editor_property('blend_in')
    blend.set_editor_property('blend_time', 0.06)
    montage.set_editor_property('blend_in', blend)
    montage.set_editor_property('blend_mode_in', unreal.MontageBlendMode.INERTIALIZATION)
    dodge.set_editor_property(field, montage)
    unreal.EditorAssetLibrary.save_loaded_asset(clip, False)
    unreal.EditorAssetLibrary.save_loaded_asset(montage, False)
    report.append({'source':source.get_path_name(), 'source_range':[start,end], 'rate':rate, 'length':clip.sequence_length, 'montage':montage.get_path_name()})
dodge.set_editor_property('_distance', 320.0)
unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
assert unreal.EditorAssetLibrary.save_loaded_asset(blueprint, False)
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(False, True)
output = root / 'Docs/Combat/Dodge'
output.mkdir(parents=True, exist_ok=True)
(output / 'animations.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('DODGE_ASSETS_OK', report)
