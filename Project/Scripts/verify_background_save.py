"""실제 스트리밍 재빌드 후 맵 저장 시 자동 보정이 적용되는지 확인한다."""
import json
from pathlib import Path
import unreal

editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert editor.load_level('/Game/Levels/MainSet08_MMO')
assert unreal.BackgroundEditorLibrary.rebuild_current_level_texture_streaming()
texture = '/Engine/EngineResources/Black.Black'
before = unreal.BackgroundEditorLibrary.get_current_level_texture_streaming_entry_count(texture)
assert before == 1,before
assert editor.save_current_level()
after = unreal.BackgroundEditorLibrary.get_current_level_texture_streaming_entry_count(texture)
assert after == 0,after
(Path(unreal.Paths.project_dir())/'Docs/Porting/MainSet08/automatic-streaming-fix.json').write_text(json.dumps({'rebuilt_black_entries':before,'saved_black_entries':after,'automatic_save_fix':True}),encoding='utf-8')
print('BACKGROUND_AUTOMATIC_SAVE_FIX_OK',before,after)
