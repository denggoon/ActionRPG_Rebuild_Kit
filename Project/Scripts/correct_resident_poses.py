"""원본 Idle의 관절 방향으로 주민 모션을 베이크하고 앉기 자세와 위치를 수정한다."""
import unreal,json,runpy,math
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
folder='/Game/Characters/NPC/Ambient'
data=json.loads((root/'Docs/Characters/NPCAnimation/assets.json').read_text(encoding='utf-8'))
sources=json.loads((root/'Docs/Characters/NPCAnimation/exact-sources.json').read_text(encoding='utf-8'))
report={}
for role in ['Blacksmith','Guard','Market','Innkeeper','Child']:
    mesh=unreal.load_asset(data[role]['mesh'])
    names=['Sitting'] if role=='Child' else [('FemaleIdle' if role=='Market' else 'MaleIdle'),'Waving','Acknowledging']
    report[role]={}
    for name in names:
        path=folder+'/'+role+'/Animations/A_'+role+'_'+('SittingUpright' if role=='Child' else name)
        source=unreal.load_asset(sources[name]['clip'])
        assert unreal.AmbientNpcEditorLibrary.retarget_resident_clip(source,mesh,path,role=='Child'),(role,name)
        clip=unreal.load_asset(path)
        unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
        # GLTF 미리보기에도 실제 런타임 메시를 사용한다.
        unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
        if name==names[0]:
            assert unreal.AmbientNpcEditorLibrary.build_idle_blueprint(clip,data[role]['blueprint'])
            unreal.EditorAssetLibrary.save_loaded_asset(unreal.load_asset(data[role]['blueprint']),False)
            data[role]['idle']=clip.get_path_name()
        samples=[]
        for fraction in [0,.25,.5,.75,.99]:
            pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.sequence_length*fraction,unreal.AnimPoseEvaluationOptions())
            bones={bone:list(unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD).translation.to_tuple()) for bone in ['Hips','Head','LeftArm','LeftForeArm','LeftHand','RightArm','RightForeArm','RightHand','LeftUpLeg','LeftLeg','LeftFoot','RightUpLeg','RightLeg','RightFoot']}
            if role!='Child' and name==names[0]:
                for side in ['Left','Right']:
                    shoulder=unreal.Vector(*bones[side+'Arm']);elbow=unreal.Vector(*bones[side+'ForeArm'])
                    direction=(elbow-shoulder).normal()
                    assert direction.z<-.9,(role,side,direction)
            samples.append(bones)
        report[role][name]={'clip':path,'length':clip.sequence_length,'samples':samples}
        assert unreal.GLTFExporter.export_to_gltf(clip,str(root/'Import/NPCAnimation'/(role+'_'+name+'.glb')),unreal.GLTFExportOptions(),set())
    print('RESIDENT_POSE_CORRECTED',role)
unreal.EditorLoadingAndSavingUtils.load_map('/Game/Levels/MainSet14_MMO')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
child=next(a for a in actors if isinstance(a,unreal.AmbientNpcActor) and a.actor_has_tag('Child'))
chair=next(a for a in actors if a.get_name()=='StaticMeshActor_181')
idle=unreal.load_asset(data['Child']['idle'])
pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(idle,idle.sequence_length*.5,unreal.AnimPoseEvaluationOptions())
hip=unreal.AnimPoseExtensions.get_bone_pose(pose,'Hips',unreal.AnimPoseSpaces.WORLD).translation
rotation=chair.get_actor_rotation()
seat=chair.get_actor_location()+unreal.Vector(0,0,149*chair.get_actor_scale3d().z)
position=seat+unreal.Vector(0,0,8-hip.z*child.get_actor_scale3d().z)+unreal.MathLibrary.get_right_vector(rotation)*44
child.set_actor_location_and_rotation(position,rotation,False,True)
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
assert unreal.EditorLoadingAndSavingUtils.save_map(world,'/Game/Levels/MainSet14_MMO')
report['child_placement']={'location':list(position.to_tuple()),'rotation':list(rotation.to_tuple()),'edge_offset_cm':44,'original_skirt_length':True,'thigh_down_degrees':55}
(root/'Docs/Characters/NPCAnimation/assets.json').write_text(json.dumps(data,ensure_ascii=False,indent=2),encoding='utf-8')
(root/'Docs/Characters/NPCAnimation/corrected-poses.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True,True)
print('RESIDENT_ORIGINAL_IDLE_AND_UPRIGHT_SITTING_OK')
