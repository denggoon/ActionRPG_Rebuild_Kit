import unreal
for folder in ['Retargeted', 'Animations']:
    a = unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/'+folder+'/A_Seoyoon_Idle')
    for retarget in [True, False]:
        o=unreal.AnimPoseEvaluationOptions()
        o.set_editor_property('should_retarget',retarget)
        p=unreal.AnimPoseExtensions.get_anim_pose_at_time(a,0,o)
        print('HEAD_DEBUG',folder,retarget,unreal.AnimPoseExtensions.get_bone_pose(p,'Head',unreal.AnimPoseSpaces.LOCAL),unreal.AnimPoseExtensions.get_bone_pose(p,'headfront',unreal.AnimPoseSpaces.WORLD).translation-unreal.AnimPoseExtensions.get_bone_pose(p,'Head',unreal.AnimPoseSpaces.WORLD).translation)
