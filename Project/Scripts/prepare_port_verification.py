"""저장되지 않은 편집 내용을 확인하고 재빌드 전에 에디터를 정상 종료한다."""
import json
from pathlib import Path
import unreal

dirty = list(unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()) + list(unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages())
report = {'dirty_packages': [p.get_path_name() for p in dirty]}
Path(unreal.Paths.project_dir(), 'Saved/port-editor-state.json').write_text(json.dumps(report), encoding='utf-8')
if dirty:
    print('저장되지 않은 편집 내용이 있어 종료하지 않습니다: ' + str(report))
else:
    unreal.SystemLibrary.quit_editor()
