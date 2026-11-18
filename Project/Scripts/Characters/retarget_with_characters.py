"""기존 전투 상태를 유지하면서 체형별 모션과 남성 이동 클립을 베이크한다."""
import unreal,json,math,runpy
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve();assets=unreal.AssetToolsHelpers.get_asset_tools();lib=unreal.EditorAssetLibrary
source_mesh=unreal.load_asset('/Game/Characters/Seoyoon/SecondaryMotion/Seoyoon_SecondaryMotion/SkeletalMeshes/Seoyoon_SecondaryMotion')
male_mesh=unreal.load_asset('/Game/Characters/With/Source/Male/SK_MaleReference')
current=json.loads((root/'Saved/CurrentPlayerAnimations.json').read_text(encoding='utf-8'))
report=json.loads((root/'Docs/Characters/With/retarget-report.json').read_text(encoding='utf-8')) if (root/'Docs/Characters/With/retarget-report.json').exists() else {}
def create(folder,name,cls,factory):
    return unreal.load_asset(folder+'/'+name) if lib.does_asset_exist(folder+'/'+name) else assets.create_asset(name,folder,cls,factory)
def rig(folder,name,mesh,male=False):
    result=create(folder,name,unreal.IKRigDefinition,unreal.IKRigDefinitionFactory());c=unreal.IKRigController.get_controller(result)
    c.set_skeletal_mesh(mesh)
    names=[str(n) for n in unreal.AnimPoseExtensions.get_bone_names(unreal.AnimPoseExtensions.get_reference_pose(mesh.skeleton))]
    prefix=next(n[:-4] for n in names if n.endswith('Hips')) if male else ''
    c.set_retarget_root(prefix+'Hips')
    for chain in list(c.get_retarget_chains()):
        c.remove_retarget_chain(chain.chain_name)
    chains=[('Spine','Spine' if male else 'Spine02','Spine2' if male else 'Spine'),('Head','Neck' if male else 'neck','Head')]
    for side in ['Left','Right']:
        chains += [(side+'Clavicle',side+'Shoulder',side+'Shoulder'),(side+'Arm',side+'Arm',side+'Hand'),(side+'Leg',side+'UpLeg',side+'Foot'),(side+'Toe',side+'ToeBase',side+'ToeBase')]
    for name,start,end in chains:
        assert prefix+start in names and prefix+end in names,(name,prefix+start,prefix+end,names)
        c.add_retarget_chain(name,prefix+start,prefix+end,'None')
    lib.save_loaded_asset(result);return result
for suffix in ['4_3','3_5','4_0','4_5']:
    if 'WithVariant=3_5' in unreal.SystemLibrary.get_command_line() and suffix!='3_5':
        continue
    folder='/Game/Characters/With/Variants/V_'+suffix+('_Final' if suffix=='3_5' else '')
    mesh=unreal.load_asset(folder+'/SK_With_'+suffix);target_rig=rig(folder,'IK_With_'+suffix,mesh)
    runs=[]
    for label,source,is_male in [('Common',source_mesh,False),('Male',male_mesh,True)]:
        sr=rig(folder,'IK_Source_'+label,source,is_male)
        rt=create(folder,'RTG_'+label+'ToWith_'+suffix,unreal.IKRetargeter,unreal.IKRetargetFactory());c=unreal.IKRetargeterController.get_controller(rt)
        c.remove_all_ops();c.set_ik_rig(unreal.RetargetSourceOrTarget.SOURCE,sr);c.set_ik_rig(unreal.RetargetSourceOrTarget.TARGET,target_rig)
        c.set_preview_mesh(unreal.RetargetSourceOrTarget.SOURCE,source);c.set_preview_mesh(unreal.RetargetSourceOrTarget.TARGET,mesh)
        c.add_default_ops();c.auto_map_chains(unreal.AutoMapChainType.EXACT,True)
        c.reset_retarget_pose(c.get_current_retarget_pose_name(unreal.RetargetSourceOrTarget.TARGET),[],unreal.RetargetSourceOrTarget.TARGET)
        c.auto_align_all_bones(unreal.RetargetSourceOrTarget.TARGET)
        reference=unreal.AnimPoseExtensions.get_reference_pose(mesh.skeleton)
        head=unreal.AnimPoseExtensions.get_bone_pose(reference,'Head',unreal.AnimPoseSpaces.WORLD)
        inverse=lambda q:unreal.Quat(-q.x,-q.y,-q.z,q.w)
        face_local=inverse(head.rotation).rotate_vector(unreal.Vector(0,1,0))
        head_rotation=unreal.Quat(0,0,0,1)
        for bone in ['Hips','Spine02','Spine01','Spine','neck','Head']:
            local=unreal.AnimPoseExtensions.get_bone_pose(reference,bone,unreal.AnimPoseSpaces.LOCAL)
            head_rotation=head_rotation*local.rotation*c.get_rotation_offset_for_retarget_pose_bone(bone,unreal.RetargetSourceOrTarget.TARGET)
        current_face=head_rotation.rotate_vector(face_local)
        factor=math.sqrt(max(1e-8,2*(1+current_face.y)))
        correction=unreal.Quat(-current_face.z/factor,0,current_face.x/factor,factor/2)
        previous=c.get_rotation_offset_for_retarget_pose_bone('Head',unreal.RetargetSourceOrTarget.TARGET)
        c.set_rotation_offset_for_retarget_pose_bone('Head',previous*inverse(head_rotation)*correction*head_rotation,unreal.RetargetSourceOrTarget.TARGET)
        for i in range(c.get_num_retarget_ops()):
            if any(word in str(c.get_op_name(i)).lower() for word in ['ik chains','ik solve','root motion']):
                c.set_retarget_op_enabled(i,False)
        lib.save_loaded_asset(rt)
        inputs=unreal.IKRetargetBatchOperationInputs()
        paths=[row['package'] for row in current if row['class'] in ['AnimSequence','AnimMontage','AnimBlueprint','BlendSpace','BlendSpace1D']] if not is_male else [str(d.package_name) for d in unreal.AssetRegistryHelpers.get_asset_registry().get_assets_by_path('/Game/Characters/With/Source/Male',False) if str(d.asset_class_path.asset_name)=='AnimSequence']
        inputs.assets_to_retarget=[lib.find_asset_data(path) for path in paths]
        inputs.source_mesh=source;inputs.target_mesh=mesh;inputs.ik_retarget_asset=rt;inputs.target_path=folder+('/Male' if is_male else '/Animation')
        inputs.search='Male' if is_male else 'Seoyoon';inputs.replace='With_'+suffix
        inputs.overwrite_existing_files=True;inputs.include_referenced_assets=False
        outputs=unreal.IKRetargetBatchOperation.run_batch_retarget(inputs)
        runs += [str(d.package_name) for d in outputs]
    anim=folder+'/Animation';male=folder+'/Male'
    definitions=[('Idle','Idle',0,8.266667,1,False),('Walk','Walk',0,1.033333,1,False),('Run','Run',0,.733333,1,False),('Jump','JumpStart',.2,.8,1.6,False),('Jump','Fall',.8,.8,1,True),('Jump','Landing',1.066667,1.666667,1.4,False),('WalkLeft','WalkLeft',0,1.033333,1,False),('WalkRight','WalkRight',0,1.033333,1,False)]
    for source,name,start,end,rate,air in definitions:
        clip=unreal.load_asset(male+'/A_With_'+suffix+'_'+source)
        assert clip,source
        assert unreal.LocomotionAnimationEditorLibrary.bake_in_place_clip(clip,anim+'/A_With_'+suffix+'_'+name,start,min(end,clip.sequence_length),rate,air,name=='JumpStart'),(suffix,name)
    jump_clip=unreal.load_asset(anim+'/A_With_'+suffix+'_JumpStart')
    runpy.run_path(str(root/'Scripts/Characters/retime_jump_start.py'))['configure'](jump_clip)
    assert lib.save_loaded_asset(jump_clip,False)
    runpy.run_path(str(root/'Scripts/Characters/correct_with_idle_posture.py'))['correct_idle'](mesh,unreal.load_asset(anim+'/A_With_'+suffix+'_Idle'))
    runpy.run_path(str(root/'Scripts/Characters/correct_jump_posture.py'))['correct_pair'](jump_clip,unreal.load_asset(anim+'/A_With_'+suffix+'_Fall'),unreal.load_asset(anim+'/A_With_'+suffix+'_Idle'))
    runpy.run_path(str(root/'Scripts/Characters/correct_with_jump_arms.py'))['configure'](jump_clip,unreal.load_asset(anim+'/A_With_'+suffix+'_Fall'),unreal.load_asset(anim+'/A_With_'+suffix+'_Landing'),unreal.load_asset(anim+'/A_With_'+suffix+'_Idle'))
    abp=unreal.load_asset(anim+'/ABP_With_'+suffix+'Locomotion')
    assert abp,(suffix,'abp')
    assert unreal.PlayerAppearanceEditorLibrary.configure_compact_body(abp)
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(False,True)
    # 실제 포즈 좌표를 남겨 크기 폭주·뒤집힘·프레임 누락을 검수한다.
    samples={}
    for name in ['Idle','Walk','Run','Attack1','GuardBlockingIdle','GuardKick','GuardSideKick']:
        clip=unreal.load_asset(anim+'/A_With_'+suffix+'_'+name)
        rows=[]
        for time in [0,clip.sequence_length*.25,clip.sequence_length*.5,clip.sequence_length*.75]:
            pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,time,unreal.AnimPoseEvaluationOptions());row={'time':time}
            for bone in ['Hips','Head','LeftHand','RightHand','LeftFoot','RightFoot']:
                t=unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD)
                row[bone]=[t.translation.x,t.translation.y,t.translation.z]
            rows.append(row)
        samples[name]=rows
    report[suffix]={'assets':runs,'samples':samples,'abp':abp.get_path_name()}
    (root/'Docs/Characters/With/retarget-report.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    print('WITH_VARIANT_RETARGET_OK',suffix,len(runs))
print('WITH_RETARGET_COMPLETE')
