"""사용자가 편집한 레벨 배치를 저장하고 패키징 입력을 기록한다."""
import json
import configparser
from pathlib import Path
import unreal

subsystem = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world = subsystem.get_editor_world()
configuration = configparser.ConfigParser(strict=False, interpolation=None)
configuration.read(Path(unreal.Paths.project_dir())/'Config/DefaultEngine.ini', encoding='utf-8-sig')
main_level = configuration['/Script/EngineSettings.GameMapsSettings']['GameDefaultMap']
if world.get_path_name().split('.')[0] != main_level:
    raise RuntimeError(f'현재 편집 레벨이 기본 플레이 레벨 {main_level}과 다릅니다.')
dirty_maps = unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()
dirty_assets = unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()
if dirty_maps and not unreal.EditorLoadingAndSavingUtils.save_packages(dirty_maps, True):
    raise RuntimeError('변경된 레벨 배치를 저장하지 못했습니다.')
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
report = {
    'map': world.get_path_name().split('.')[0],
    'saved_map_packages': [package.get_name() for package in dirty_maps],
    'other_dirty_assets': [package.get_name() for package in dirty_assets],
    'actors': [
        {'name': actor.get_name(), 'label': actor.get_actor_label(),
         'location': list(actor.get_actor_location().to_tuple()),
         'rotation': list(actor.get_actor_rotation().to_tuple()),
         'scale': list(actor.get_actor_scale3d().to_tuple())}
        for actor in actors
    ]
}
output = Path(unreal.Paths.project_dir()) / 'Saved/Logs/LayoutPackageInput.json'
output.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
unreal.log('LAYOUT_PACKAGE_INPUT_SAVED')
