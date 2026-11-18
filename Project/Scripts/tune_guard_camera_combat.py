"""가드 킥의 구간별 속도와 연결 시점을 전투 자료에 저장한다."""
import json
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve()
settings=unreal.load_asset('/Game/Combat/Guard/DA_CharacterGuard')
assert settings
stages=list(settings.get_editor_property('_kicks'))
rows=[]
for index,stage in enumerate(stages):
    rates={'_windupPlayRate':2.4,'_swingPlayRate':2.8,'_recoveryPlayRate':2.6,'_chainedWindupPlayRate':3.8,'_chainAt':.64}
    for name,value in rates.items():
        stage.set_editor_property(name,value)
    montage=stage.get_editor_property('_montage')
    blend=montage.get_editor_property('blend_in')
    blend.set_editor_property('blend_time',.06)
    montage.set_editor_property('blend_in',blend)
    assert unreal.EditorAssetLibrary.save_loaded_asset(montage,False)
    stages[index]=stage
    rows.append({'stage':index+1,'source_length':montage.get_play_length(),'rates':rates,'hit_start':stage.get_editor_property('_hitStart'),'hit_end':stage.get_editor_property('_hitEnd')})
settings.set_editor_property('_kicks',stages)
assert unreal.EditorAssetLibrary.save_loaded_asset(settings,False)
(root/'Docs/Combat/GuardPlan/camera-kick-timing.json').write_text(json.dumps({'updated':'2026-10-29','movement':'카메라 수평 기준 입력, 가드 방향 고정','stages':rows},ensure_ascii=False,indent=2),encoding='utf-8')
print('GUARD_CAMERA_KICK_TIMING_OK')
