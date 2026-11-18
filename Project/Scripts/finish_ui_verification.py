"""검증용 PIE 창 설정을 복원하고 생성 재질의 사용 플래그를 저장한다."""
import json
from pathlib import Path
import unreal
settings=unreal.get_default_object(unreal.load_class(None,'/Script/UnrealEd.LevelEditorPlaySettings'))
path=Path(unreal.Paths.project_dir(),'Saved/port-play-settings.json')
if path.exists():
    for key,value in json.loads(path.read_text()).items():
        settings.set_editor_property(key,value)
for package in unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages():
    if package.get_path_name().startswith('/Game/Ported/TestLevel/StylizedLook/'):
        unreal.EditorAssetLibrary.save_asset(package.get_path_name())
print('PIE 창 설정 복원 및 생성 재질 저장 완료')
