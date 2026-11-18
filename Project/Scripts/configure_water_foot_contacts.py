"""이동 모션의 발 높이에서 접촉 후보를 찾고 좌우 알림과 깊이 곡선을 저장한다."""
import json
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
paths=['/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_'+name for name in ['Walk','Run']]
paths+=['/Game/Characters/Seoyoon/Targeting/Animations/A_Seoyoon_'+name for name in ['WalkBack','WalkLeft','WalkRight']]
report=[]
for path in paths:
    clip=unreal.load_asset(path)
    assert clip, path
    count=max(60,round(clip.sequence_length*120))
    samples=[]
    for index in range(count):
        time=clip.sequence_length*index/count
        pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,time,unreal.AnimPoseEvaluationOptions())
        feet={bone:list(unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD).translation.to_tuple()) for bone in ['LeftFoot','RightFoot']}
        samples.append({'time':time,**feet})
    contacts=[]
    for bone in ['LeftFoot','RightFoot']:
        heights=[sample[bone][2] for sample in samples]
        low,high=min(heights),max(heights)
        assert high-low>.5,(path,bone,low,high)
        threshold=low+(high-low)*.12
        indices=[i for i in range(count) if heights[i]<=threshold and heights[(i-1)%count]>threshold]
        # 디딘 발의 작은 흔들림은 새 발걸음으로 취급하지 않는다.
        indices=[i for i in indices if max(heights[(i-j)%count] for j in range(1,max(2,round(count*.4))))-low>(high-low)*.5]
        selected=[]
        for i in indices:
            if not selected or (i-selected[-1])/count>.2:
                selected.append(i)
        assert selected,(path,bone)
        contacts.append([samples[i]['time'] for i in selected])
    assert unreal.WeatherEditorLibrary.set_water_foot_notifies(path,contacts[0],contacts[1]),path
    report.append({'asset':path,'length':clip.sequence_length,'left':contacts[0],'right':contacts[1],'samples':samples})
for path in ['/Game/Characters/Seoyoon/Locomotion/BS_SeoyoonMovement','/Game/Characters/Seoyoon/Targeting/BS_SeoyoonTargeting']:
    blend=unreal.load_asset(path)
    blend.set_editor_property('notify_trigger_mode',unreal.NotifyTriggerMode.HIGHEST_WEIGHTED_ANIMATION)
    assert unreal.EditorAssetLibrary.save_loaded_asset(blend)
abp=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/ABP_SeoyoonLocomotion')
unreal.BlueprintEditorLibrary.compile_blueprint(abp)
assert unreal.EditorAssetLibrary.save_loaded_asset(abp)
assert unreal.WeatherEditorLibrary.build_water_contact_profile()
profile=unreal.load_asset('/Game/Environment/Water/DA_WaterContactProfile')
surface=unreal.load_asset('/Game/Environment/Water/DA_MainSet14_MMO')
surface.set_editor_property('_contactProfile',profile)
assert unreal.EditorAssetLibrary.save_loaded_asset(surface)
directory=root/'Docs/WaterInteraction/FootContact'
directory.mkdir(parents=True,exist_ok=True)
(directory/'animation-contacts.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('WATER_FOOT_CONTACTS_SAVED',[(item['asset'],item['left'],item['right']) for item in report])
