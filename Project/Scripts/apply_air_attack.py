"""캐스팅 모션에서 머뭇거리는 구간을 제외하고 공중 내려찍기를 구성한다."""
import json
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
folder='/Game/Characters/Seoyoon/Combat'
source=unreal.load_asset(folder+'/Retargeted/A_Seoyoon_AirSlam')
assert source
profile=json.loads((root/'Scripts/AnimationProfiles/Seoyoon.json').read_text(encoding='utf-8'))
posture=unreal.AnimationPostureSettings()
for field,value in profile['posture'].items():
    words=field.split('_')
    posture.set_editor_property('_'+words[0]+''.join(word.capitalize() for word in words[1:]),value)
# 공중 공격의 숙인 자세를 유지하도록 목과 시선 보정량을 줄인다.
posture.set_editor_property('_neckCorrectionLimitDegrees',10.0)
posture.set_editor_property('_headCorrectionLimitDegrees',15.0)
posture.set_editor_property('_headRollMotionScale',1.0)
attack_set=unreal.load_asset(folder+'/DA_SeoyoonAttacks')
report=[]
for name,start_frame,end_frame,rate,blend in [('Raise',10,22,2.2,.07),('Strike',42,74,3.0,.06),('Hold',74,74,1,.04)]:
    path=folder+'/Animations/A_Seoyoon_AirSlam'+name
    assert unreal.LocomotionAnimationEditorLibrary.bake_in_place_clip(source,path,start_frame/30,end_frame/30,rate,False,True)
    clip=unreal.load_asset(path)
    assert unreal.AnimationPostureBaker.bake_posture(clip,posture)
    montage_path=folder+'/Montages/AM_Seoyoon_AirSlam'+name
    unreal.CharacterCombatEditorLibrary.build_attack_montage(clip,montage_path)
    montage=unreal.load_asset(montage_path)
    settings=montage.get_editor_property('blend_in')
    settings.set_editor_property('blend_time',blend)
    montage.set_editor_property('blend_in',settings)
    montage.set_editor_property('blend_mode_in',unreal.MontageBlendMode.INERTIALIZATION)
    attack_set.set_editor_property('_air'+name+'Montage',montage)
    unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
    unreal.EditorAssetLibrary.save_loaded_asset(montage,False)
    report.append({'phase':name,'frames':[start_frame,end_frame],'source_fps':30,'playback_rate':rate,'length':clip.sequence_length,'montage':montage_path})
attack_set.set_editor_property('_airRecoveryDuration',.35)
attack_set.set_editor_property('_airDiveSpeed',1500.0)
attack_set.set_editor_property('_airLiftSpeed',350.0)
attack_set.set_editor_property('_airLiftHeight',20.0)
assert unreal.EditorAssetLibrary.save_loaded_asset(attack_set,False)
(root/'Docs/Combat/air-slam-applied.json').write_text(json.dumps({'source':source.get_path_name(),'excluded_frames':[23,41],'phases':report,'landing_hold_seconds':.35,'dive_speed_cm_s':1500,'posture_limits_degrees':{'neck':10,'head':15}},ensure_ascii=False,indent=2),encoding='utf-8')
print('AIR_SLAM_APPLIED_OK')
