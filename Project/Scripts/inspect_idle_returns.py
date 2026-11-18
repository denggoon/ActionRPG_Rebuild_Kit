"""기본 팔 자세와 동작별 Idle 복귀 설정을 기록한다."""
import json
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve()
output=root/'Docs/Animation/IdleRecovery'
output.mkdir(parents=True,exist_ok=True)
idle=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_Idle')
pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(idle,0,unreal.AnimPoseEvaluationOptions())
bones={}
for bone in ['LeftArm','LeftForeArm','LeftHand','RightArm','RightForeArm','RightHand']:
    t=unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD)
    bones[bone]=list(t.translation.to_tuple())
bp=unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
defaults=unreal.get_default_object(bp.generated_class())
dodge=defaults.get_component_by_class(unreal.CharacterDodgeComponent)
combat=defaults.get_component_by_class(unreal.CharacterCombatComponent)
attack=combat.get_editor_property('_attackSet')
montages=[dodge.get_editor_property(n) for n in ['_standingMontage','_movingMontage']]+list(dodge.get_editor_property('_quickStepMontages'))
montages += [stage.get_editor_property('_montage') for stage in attack.get_editor_property('_stages')]
montages += [attack.get_editor_property(n) for n in ['_airRaiseMontage','_airStrikeMontage','_airHoldMontage']]
montages += list(defaults.get_component_by_class(unreal.IdleVariationComponent).get_editor_property('_montages'))
report={'bones':bones,'montages':[]}
for montage in montages:
    report['montages'].append({'path':montage.get_path_name(),'auto':montage.get_editor_property('enable_auto_blend_out'),'blend_out':montage.get_editor_property('blend_out').get_editor_property('blend_time'),'mode':str(montage.get_editor_property('blend_mode_out'))})
(output/'before.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('IDLE_RETURN_INSPECT',report)
