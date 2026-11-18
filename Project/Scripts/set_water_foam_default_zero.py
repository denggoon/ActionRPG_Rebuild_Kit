"""현재 패키지 프로필의 물가 조명 영향 기본값만 0으로 변경한다."""
import json
from pathlib import Path
import unreal
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Levels/MainSet31_MMO')
controller=next(a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if isinstance(a,unreal.TimeOfDayController))
profile=controller.get_editor_property('_profile')
values=dict(profile.get_editor_property('_settings'))
before={str(k):v for k,v in values.items()}
assert len(values) in [108,118],len(values)
# 이전 프로필은 나머지 새 항목에도 같은 기본값을 보충해 온전한 설정으로 저장한다.
for phase in ['Dawn','Dusk']:
    for channel in ['R','G','B','I']:values.setdefault(unreal.Name(phase+'Foam'+channel),1.0)
values.setdefault(unreal.Name('WaterFoamReflection'),1.0)
values[unreal.Name('WaterFoamLighting')]=0.0
assert len(values)==118,len(values)
profile.set_editor_property('_settings',values)
assert unreal.EditorAssetLibrary.save_loaded_asset(profile)
folder=Path('D:/Portfolio/UnrealProjects/MMO/Docs/WaterInteraction/ColorControls')
report={'profile':profile.get_path_name(),'before_count':len(before),'after_count':len(values),'default_lighting':values[unreal.Name('WaterFoamLighting')],'other_existing_values_preserved':all(v==values[unreal.Name(k)] for k,v in before.items() if k!='WaterFoamLighting')}
assert report['other_existing_values_preserved']
(folder/'default-zero.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('WATER_FOAM_DEFAULT_ZERO',report)
