"""대기 모션의 상체 기울기와 편집 API를 확인한다."""
import unreal,json,math
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
rows={}
for suffix in ['3_5','4_0','4_3','4_5']:
    folder='/Game/Characters/With/Variants/V_'+suffix+('_Final' if suffix=='3_5' else '')
    clip=unreal.load_asset(folder+'/Animation/A_With_'+suffix+'_Idle')
    pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,.2,unreal.AnimPoseEvaluationOptions())
    rows[suffix]={str(n):str(unreal.AnimPoseExtensions.get_bone_pose(pose,n,unreal.AnimPoseSpaces.WORLD)) for n in ['Hips','Spine02','Spine01','Spine','neck','Head']}
    if suffix=='3_5':
        print('WITH_CONTROLLER',clip.get_editor_property('controller'))
        print('WITH_MODEL',clip.get_editor_property('data_model_interface'))
        print('WITH_CONTROLLER_DOC',unreal.AnimDataController.set_bone_track_keys.__doc__)
        print('WITH_MODEL_DOC',unreal.AnimDataModel.get_number_of_keys.__doc__)
(root/'Saved/WithIdlePostureBefore.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
print('WITH_IDLE_POSTURE_INSPECTED')
