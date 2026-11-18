"""캐릭터별 모션 자료·공유 화풍 재질·런타임 미리보기를 연결한다."""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;tools=unreal.AssetToolsHelpers.get_asset_tools();edit=unreal.MaterialEditingLibrary
for part in ['Face','Hair','Lo','Up']:
    material=unreal.load_asset('/Game/Characters/With/Materials/M_With_'+part)
    edit.set_material_usage(material,unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    edit.set_material_usage(material,unreal.MaterialUsage.MATUSAGE_MORPH_TARGETS)
    edit.recompile_material(material)
    lib.save_loaded_asset(material,False)
folder='/Game/Characters/With/Profiles'
bp=unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon');cdo=unreal.get_default_object(bp.generated_class())
def create(path,cls,factory):
    return unreal.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(path.rsplit('/',1)[1],path.rsplit('/',1)[0],cls,factory)
def data(path,cls):
    factory=unreal.DataAssetFactory();factory.set_editor_property('data_asset_class',cls)
    return create(path,cls,factory)
combat=cdo.get_component_by_class(unreal.CharacterCombatComponent);guard=cdo.get_component_by_class(unreal.CharacterGuardComponent)
dodge=cdo.get_component_by_class(unreal.CharacterDodgeComponent);idle=cdo.get_component_by_class(unreal.IdleVariationComponent)
poses={};rows=[]
for index,suffix in enumerate(['Seoyoon','3_5','4_0','4_3','4_5']):
    key='Seoyoon' if index==0 else 'With_'+suffix
    profile=data(folder+'/DA_Player_'+key,unreal.PlayerCharacterProfile)
    profile.set_editor_property('_id',key)
    profile.set_editor_property('_displayName',unreal.Text('서윤' if index==0 else '위드 · '+suffix.replace('_','.').replace('4.0','4')+'등신'))
    variant='/Game/Characters/With/Variants/V_'+suffix+('_Final' if suffix=='3_5' else '')
    anim=variant+'/Animation'
    def remap(asset):
        if not index or not asset:
            return asset
        path=anim+'/'+asset.get_name().replace('Seoyoon','With_'+suffix)
        result=unreal.load_asset(path);assert result,path
        return result
    mesh=cdo.mesh.get_editor_property('skeletal_mesh_asset') if not index else unreal.load_asset(variant+'/SK_With_'+suffix)
    profile.set_editor_property('_mesh',mesh)
    profile.set_editor_property('_animationClass',cdo.mesh.get_editor_property('anim_class') if not index else unreal.load_asset(anim+'/ABP_With_'+suffix+'Locomotion').generated_class())
    if index:
        animation=unreal.load_asset(anim+'/ABP_With_'+suffix+'Locomotion')
        clips=lambda names:[unreal.load_asset(anim+'/A_With_'+suffix+'_'+name) for name in names]
        assert unreal.TargetingAnimationEditorLibrary.configure_targeting_movement(animation,anim+'/BS_With_'+suffix+'Targeting',clips(['Idle','Walk','WalkBack','WalkLeft','WalkRight']))
        assert unreal.GuardAnimationEditorLibrary.configure_guard(animation,anim,clips(['GuardBlocking','GuardBlockingIdle','GuardWalk','GuardStrafe','WalkBack']))
        assert unreal.PlayerAppearanceEditorLibrary.configure_compact_body(animation)
    for field,source in [('_idle','_idleAnimation'),('_run','_runAnimation'),('_jump','_jumpAnimation')]:
        profile.set_editor_property(field,remap(cdo.get_editor_property(source)))
    attack=combat.get_editor_property('_attackSet');settings=guard.get_editor_property('_settings')
    if index:
        path=folder+'/DA_Attacks_'+key
        attack=unreal.load_asset(path) if lib.does_asset_exist(path) else lib.duplicate_asset(attack.get_path_name(),path)
        for field in ['_airRaiseMontage','_airStrikeMontage','_airHoldMontage']:
            attack.set_editor_property(field,remap(attack.get_editor_property(field)))
        stages=attack.get_editor_property('_stages')
        for stage_index,stage in enumerate(stages):
            stage.set_editor_property('_montage',remap(stage.get_editor_property('_montage')))
            stages[stage_index]=stage
        attack.set_editor_property('_stages',stages)
        path=folder+'/DA_Guard_'+key
        settings=unreal.load_asset(path) if lib.does_asset_exist(path) else lib.duplicate_asset(settings.get_path_name(),path)
        kicks=settings.get_editor_property('_kicks')
        for kick_index,kick in enumerate(kicks):
            kick.set_editor_property('_montage',remap(kick.get_editor_property('_montage')))
            kicks[kick_index]=kick
        settings.set_editor_property('_kicks',kicks)
        reference=unreal.AnimPoseExtensions.get_reference_pose(mesh.skeleton)
        feet=[unreal.AnimPoseExtensions.get_bone_pose(reference,side+'Foot',unreal.AnimPoseSpaces.WORLD).translation.z for side in ['Left','Right']]
        profile.set_editor_property('_soleOffset',sum(feet)/2)
        for name in ['Walk','Run','WalkLeft','WalkRight']:
            clip=unreal.load_asset(anim+'/A_With_'+suffix+'_'+name)
            contacts=[]
            for side in ['Left','Right']:
                heights=[]
                for sample in range(90):
                    pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.sequence_length*sample/90,unreal.AnimPoseEvaluationOptions())
                    heights.append(unreal.AnimPoseExtensions.get_bone_pose(pose,side+'Foot',unreal.AnimPoseSpaces.WORLD).translation.z)
                threshold=min(heights)+(max(heights)-min(heights))*.15
                crossing=next((i for i in range(90) if heights[i]<=threshold and heights[(i-1)%90]>threshold),heights.index(min(heights)))
                contacts.append([clip.sequence_length*crossing/90])
            assert unreal.WeatherEditorLibrary.set_water_foot_notifies(clip.get_path_name(),contacts[0],contacts[1])
        target_guard=unreal.load_asset(anim+'/A_With_'+suffix+'_GuardBlockingIdle')
        source_guard=unreal.load_asset('/Game/Characters/Seoyoon/Guard/Animations/A_Seoyoon_GuardBlockingIdle')
        target_pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(target_guard,target_guard.sequence_length*.5,unreal.AnimPoseEvaluationOptions())
        source_pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(source_guard,source_guard.sequence_length*.5,unreal.AnimPoseEvaluationOptions())
        inverse=lambda q:unreal.Quat(-q.x,-q.y,-q.z,q.w)
        params={}
        for side in ['Right','Left']:
            hand=unreal.AnimPoseExtensions.get_bone_pose(reference,side+'Hand',unreal.AnimPoseSpaces.WORLD)
            palm=inverse(hand.rotation).rotate_vector(unreal.Vector(-1.2 if side=='Left' else 1.2,0,-4.5))
            old=unreal.AnimPoseExtensions.get_bone_pose(source_pose,side+'Hand',unreal.AnimPoseSpaces.WORLD)
            new=unreal.AnimPoseExtensions.get_bone_pose(target_pose,side+'Hand',unreal.AnimPoseSpaces.WORLD)
            axis=inverse(new.rotation).rotate_vector(old.rotation.rotate_vector(unreal.Vector(0,-1,0)))
            params[side+'Palm']=palm;params[side+'Axis']=axis
            attack.set_editor_property('_'+side.lower()+'PalmLocal',palm)
            attack.set_editor_property('_'+side.lower()+'GripAxis',axis)
            if side=='Right':
                attack.set_editor_property('_gripForward',inverse(new.rotation).rotate_vector(old.rotation.rotate_vector(unreal.Vector(0,0,1))))
        attack.set_editor_property('_gripSpacing',8.0);attack.set_editor_property('_palmOffset',4.5)
        assert unreal.PlayerAppearanceEditorLibrary.configure_compact_body(animation,params['RightPalm'],params['LeftPalm'],params['RightAxis'],params['LeftAxis'],8.0)
        lib.save_loaded_asset(attack,False);lib.save_loaded_asset(settings,False)
    profile.set_editor_property('_attacks',attack);profile.set_editor_property('_guard',settings)
    for field,source in [('_standingDodge','_standingMontage'),('_movingDodge','_movingMontage')]:
        profile.set_editor_property(field,remap(dodge.get_editor_property(source)))
    profile.set_editor_property('_quickSteps',[remap(x) for x in dodge.get_editor_property('_quickStepMontages')])
    profile.set_editor_property('_idleVariations',[remap(x) for x in idle.get_editor_property('_montages')])
    profile.set_editor_property('_meshTransform',unreal.Transform(location=cdo.mesh.get_editor_property('relative_location'),rotation=cdo.mesh.get_editor_property('relative_rotation'),scale=cdo.mesh.get_editor_property('relative_scale3d')))
    bindings=[]
    if index:
        mesh_materials=mesh.get_editor_property('materials')
        for material_index,material_slot in enumerate(mesh_materials):
            label=str(material_slot.get_editor_property('imported_material_slot_name')).lower()
            part=next(p for p in ['Face','Hair','Lo','Up'] if p.lower() in label)
            material_slot.set_editor_property('material_interface',unreal.load_asset('/Game/Characters/With/Materials/M_With_'+part))
            mesh_materials[material_index]=material_slot
        mesh.set_editor_property('materials',mesh_materials)
        lib.save_loaded_asset(mesh,False)
    for slot_index,slot in enumerate(mesh.get_editor_property('materials')):
        material=(cdo.mesh.get_material(slot_index) or slot.material_interface) if not index else slot.material_interface
        if not material:
            material=unreal.load_asset('/Game/Ported/TestLevel/M_SeoyoonSurface')
        assert material,(key,slot_index)
        binding=unreal.PlayerMaterialStyle();binding.set_editor_property('_original',material)
        for field,prefix in [('_cel','MI_Cel_'),('_mobile','MI_Mabinogi_Cel_'),('_painted','MI_TreeOfSavior_Cel_')]:
            if not index:
                styled=unreal.load_asset('/Game/Ported/TestLevel/StylizedLook/'+prefix+material.get_name())
                if not styled:
                    styled=material
            else:
                part=next(p for p in ['Face','Hair','Lo','Up'] if p in material.get_name())
                path='/Game/Characters/With/Materials/'+prefix+'With_'+part
                original=unreal.load_asset('/Game/Ported/TestLevel/StylizedLook/'+prefix+'M_SeoyoonSurface')
                styled=unreal.load_asset(path) if lib.does_asset_exist(path) else lib.duplicate_asset(original.get_path_name(),path)
                edit.set_material_instance_texture_parameter_value(styled,'BaseMap',unreal.load_asset('/Game/Characters/With/Textures/T_With_'+part+'_BaseColor'))
                edit.update_material_instance(styled);lib.save_loaded_asset(styled)
            binding.set_editor_property(field,styled)
        bindings.append(binding)
    profile.set_editor_property('_materials',bindings)
    if index:
        preview='/Game/Characters/With/Preview/T_With_'+suffix
        if not lib.does_asset_exist(preview):
            task=unreal.AssetImportTask();task.filename=str(root/'Docs/Characters/With/Preview'/('With_'+suffix+'.png'));task.destination_path='/Game/Characters/With/Preview';task.destination_name='T_With_'+suffix;task.automated=True;task.save=True
            tools.import_asset_tasks([task])
        profile.set_editor_property('_thumbnail',unreal.load_asset(preview))
    assert lib.save_loaded_asset(profile)
    rows.append({'id':key,'profile':profile.get_path_name(),'mesh':mesh.get_path_name()})
    reference=unreal.AnimPoseExtensions.get_reference_pose(mesh.skeleton)
    def transforms(pose):
        result={}
        for name in unreal.AnimPoseExtensions.get_bone_names(pose):
            t=unreal.AnimPoseExtensions.get_bone_pose(pose,name,unreal.AnimPoseSpaces.WORLD)
            result[str(name)]={'p':[t.translation.x,t.translation.y,t.translation.z],'q':[t.rotation.w,t.rotation.x,t.rotation.y,t.rotation.z]}
        return result
    if index==3:
        poses={'reference':transforms(reference),'samples':{}}
        for name,fraction in [('Idle',.2),('Walk',.25),('Run',.25),('GuardBlockingIdle',.5),('GuardSideKick',.46),('Attack1',.4)]:
            clip=unreal.load_asset(anim+'/A_With_'+suffix+'_'+name)
            poses['samples'][name]=transforms(unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.sequence_length*fraction,unreal.AnimPoseEvaluationOptions()))
preview='/Game/Characters/With/Preview'
target=create(preview+'/RT_PlayerPreview',unreal.TextureRenderTarget2D,unreal.TextureRenderTargetFactoryNew())
material=create(preview+'/M_PlayerPreview',unreal.Material,unreal.MaterialFactoryNew())
edit.delete_all_material_expressions(material)
material.set_editor_property('material_domain',unreal.MaterialDomain.MD_UI)
material.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT)
texture=edit.create_material_expression(material,unreal.MaterialExpressionTextureSampleParameter2D)
texture.set_editor_property('parameter_name','Preview');texture.set_editor_property('texture',target);texture.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
inverse=edit.create_material_expression(material,unreal.MaterialExpressionOneMinus)
assert edit.connect_material_expressions(texture,'A',inverse,''),edit.get_material_expression_input_names(inverse)
edit.connect_material_property(texture,'RGB',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
edit.connect_material_property(inverse,'',unreal.MaterialProperty.MP_OPACITY)
edit.recompile_material(material);lib.save_loaded_asset(material)
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(False,True)
(root/'Docs/Characters/With/profiles.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
(root/'Saved/WithPosePreview.json').write_text(json.dumps(poses,indent=2),encoding='utf-8')
print('PLAYER_PROFILES_CONFIGURED',len(rows))
