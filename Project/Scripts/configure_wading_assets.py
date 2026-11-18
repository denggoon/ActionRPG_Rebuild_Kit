"""기존 수면을 보존하는 형식으로 큰 동작 재질·곡선·공격 알림을 갱신한다."""
from pathlib import Path
import json
import runpy
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
runpy.run_path(str(root/'Scripts/create_water_assets.py'))
assert unreal.WeatherEditorLibrary.build_water_contact_profile()
attack_set=unreal.load_asset('/Game/Characters/Seoyoon/Combat/DA_SeoyoonAttacks')
assert attack_set
report=[]
for stage in attack_set.get_editor_property('_stages'):
    montage=stage.get_editor_property('_montage')
    start=stage.get_editor_property('_advanceStart')
    end=stage.get_editor_property('_advanceEnd')
    progress=max(.2,min(.5,(start+end)*.5))
    time=montage.sequence_length*progress
    assert unreal.WeatherEditorLibrary.set_water_action_notify(montage.get_path_name(),time)
    report.append({'montage':montage.get_path_name(),'time':time,'progress':progress})
abp=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/ABP_SeoyoonLocomotion')
unreal.BlueprintEditorLibrary.compile_blueprint(abp)
assert unreal.EditorAssetLibrary.save_loaded_asset(abp)
directory=root/'Docs/WaterInteraction/Wading'
directory.mkdir(parents=True,exist_ok=True)
(directory/'attack-notifies.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('WADING_ASSETS_SAVED',report)
