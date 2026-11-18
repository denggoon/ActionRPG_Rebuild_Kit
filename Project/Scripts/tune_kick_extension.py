"""기존 준비·판정·회수 속도를 보존하고 옆차기 강조 시간만 저장한다."""
import json
from pathlib import Path
import unreal

settings = unreal.load_asset('/Game/Combat/Guard/DA_CharacterGuard')
assert settings
stages = list(settings.get_editor_property('_kicks'))
assert len(stages) == 2
rows = []
for index, stage in enumerate(stages):
    stage.set_editor_property('_extensionExtraSeconds', .14 if index == 1 else 0)
    stage.set_editor_property('_extensionCenter', .46)
    stage.set_editor_property('_extensionHalfWidth', .04)
    stages[index] = stage
    rows.append({name: stage.get_editor_property(name) for name in (
        '_extensionExtraSeconds', '_extensionCenter', '_extensionHalfWidth',
        '_windupPlayRate', '_swingPlayRate', '_recoveryPlayRate', '_chainedWindupPlayRate')})
settings.set_editor_property('_kicks', stages)
assert unreal.EditorAssetLibrary.save_loaded_asset(settings, False)
output = Path(unreal.Paths.project_dir()) / 'Docs/Combat/KickEffects'
output.mkdir(parents=True, exist_ok=True)
(output / 'settings.json').write_text(json.dumps(rows, ensure_ascii=False, indent=2), encoding='utf-8')
print('KICK_EXTENSION_SETTINGS_OK')
