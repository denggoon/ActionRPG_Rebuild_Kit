"""사용자 공격 FBX를 임포트하고 기존 리타깃 설정으로 대상 골격에 적용한다."""
import json
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve()
folder='/Game/Characters/Seoyoon/Combat'
source_mesh=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Source/SK_MixamoFemale')
target_mesh=unreal.load_asset(json.loads((root/'Docs/Porting/SeoyoonLocomotion/baseline.json').read_text(encoding='utf-8'))['mesh'])
retargeter=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/RTG_MixamoToSeoyoon')
unreal.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
assets=unreal.AssetToolsHelpers.get_asset_tools()
animations=[]
for filename,name in [('Two Hand Sword Combo.fbx','SwordCombo'),('Great Sword Jump Attack.fbx','JumpAttack')]:
    path=folder+'/Source/A_Mixamo_'+name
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
        task.filename=str(root.parent/filename)
        task.destination_path=folder+'/Source'
        task.destination_name='A_Mixamo_'+name
        task.automated=True
        task.save=True
        task.options=options
        task.factory=unreal.FbxFactory()
        assets.import_asset_tasks([task])
        clip=unreal.load_asset(path)
    assert clip,name
    animations.append(clip)
inputs=unreal.IKRetargetBatchOperationInputs()
inputs.assets_to_retarget=[unreal.EditorAssetLibrary.find_asset_data(x.get_path_name()) for x in animations]
inputs.source_mesh=source_mesh
inputs.target_mesh=target_mesh
inputs.ik_retarget_asset=retargeter
inputs.target_path=folder+'/Retargeted'
inputs.search='A_Mixamo_';inputs.replace='A_Seoyoon_'
inputs.overwrite_existing_files=True
inputs.include_referenced_assets=False
unreal.IKRetargetBatchOperation.run_batch_retarget(inputs)
report={}
for name in ['SwordCombo','JumpAttack']:
    clip=unreal.load_asset(folder+'/Retargeted/A_Seoyoon_'+name)
    assert clip,name
    samples=[]
    for index in range(unreal.AnimationLibrary.get_num_frames(clip)+1):
        time=clip.sequence_length*index/unreal.AnimationLibrary.get_num_frames(clip)
        pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,time,unreal.AnimPoseEvaluationOptions())
        row={'time':time}
        for bone in ['Hips','Spine02','Spine01','Spine','neck','Head','headfront','LeftShoulder','LeftArm','LeftForeArm','LeftHand','RightShoulder','RightArm','RightForeArm','RightHand','LeftUpLeg','LeftLeg','LeftFoot','RightUpLeg','RightLeg','RightFoot']:
            p=unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD)
            row[bone]=[p.translation.x,p.translation.y,p.translation.z]
        samples.append(row)
    report[name]={'length':clip.sequence_length,'frames':unreal.AnimationLibrary.get_num_frames(clip),'samples':samples}
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(False,True)
(root/'Docs/Combat/attack-retarget.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('ATTACK_RETARGET_OK')

