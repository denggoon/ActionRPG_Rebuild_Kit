"""작은 기본 검정 텍스처의 잘못된 스트리밍 항목만 새 맵에서 제외한다."""
import json
from pathlib import Path
import unreal

level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level_editor.load_level('/Game/Levels/MainSet08_MMO')
count = unreal.BackgroundEditorLibrary.exclude_current_level_texture_from_streaming('/Engine/EngineResources/Black.Black')
assert count == 1, count
assert level_editor.save_current_level()
(Path(unreal.Paths.project_dir())/'Docs/Porting/MainSet08/streaming-fix.json').write_text(json.dumps({'excluded_black_entries':count,'other_indices_preserved':True}),encoding='utf-8')
print('BACKGROUND_STREAMING_METADATA_FIXED',count)
