"""지상 공격의 준비·휘두르기·회복 속도와 연결 시간을 조절한다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
profile = json.loads((root/'Scripts/AnimationProfiles/GreatswordTiming.json').read_text(encoding='utf-8'))
settings = unreal.load_asset('/Game/Characters/Seoyoon/Combat/DA_SeoyoonAttacks')
assert settings
stages = list(settings.get_editor_property('_stages'))
report = []
for index, timing in enumerate(profile['stages']):
    stage = stages[index]
    for name, value in [('windup', '_windupPlayRate'), ('swing', '_swingPlayRate'), ('recovery', '_recoveryPlayRate')]:
        stage.set_editor_property(value, timing[name])
    montage = stage.get_editor_property('_montage')
    blend = montage.get_editor_property('blend_in')
    blend.set_editor_property('blend_time', timing['blend_in'])
    montage.set_editor_property('blend_in', blend)
    assert unreal.EditorAssetLibrary.save_loaded_asset(montage, False)
    stages[index] = stage
    report.append({'stage': index+1, 'rates': timing, 'original_length_seconds': montage.get_play_length(),
                   'advance_cm': stage.get_editor_property('_advanceDistance')})
settings.set_editor_property('_stages', stages)
assert unreal.EditorAssetLibrary.save_loaded_asset(settings, False)
(root/'Docs/Combat/ground-timing-applied.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
unreal.log('GROUND_ATTACK_TIMING_APPLIED')
