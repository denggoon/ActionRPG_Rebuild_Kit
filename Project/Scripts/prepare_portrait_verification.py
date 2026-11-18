"""검증용 PIE 창 크기를 저장한 뒤 세로 창으로 설정한다."""
import json
from pathlib import Path
import unreal
settings=unreal.get_default_object(unreal.load_class(None,"/Script/UnrealEd.LevelEditorPlaySettings"))
path=Path(unreal.Paths.project_dir(),'Saved/port-play-settings.json')
if not path.exists():
    path.write_text(json.dumps({key:settings.get_editor_property(key) for key in ['NewWindowWidth','NewWindowHeight']}))
settings.set_editor_property('NewWindowWidth',720)
settings.set_editor_property('NewWindowHeight',1280)
print('세로 PIE 창 크기 설정 완료')


