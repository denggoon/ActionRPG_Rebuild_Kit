import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve();report={}
for role in ['Blacksmith','Child']:
    path='/Game/Characters/NPC/Ambient/'+role
    mesh=unreal.load_asset(path+'/SK_'+role);clip=unreal.load_asset(path+'/Animations/A_'+role+('_Sitting' if role=='Child' else '_MaleIdle'))
    ref=unreal.AnimPoseExtensions.get_reference_pose(mesh.skeleton); pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,0,unreal.AnimPoseEvaluationOptions())
    report[role]={}
    for name in ['Rig_'+role,'Hips','Spine','Spine1','Spine2','Neck','Head','LeftUpLeg']:
        report[role][name]={'ref':str(unreal.AnimPoseExtensions.get_bone_pose(ref,name,unreal.AnimPoseSpaces.LOCAL)),'anim':str(unreal.AnimPoseExtensions.get_bone_pose(pose,name,unreal.AnimPoseSpaces.LOCAL))}
(root/'Docs/Characters/NPCAnimation/pose-scales.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('NPC_POSE_SCALES_OK')
