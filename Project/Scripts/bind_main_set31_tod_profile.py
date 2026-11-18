"""복제한 TOD 프로필을 실제 파일로 저장하고 새 레벨의 참조를 재연결한다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir())
library = unreal.EditorAssetLibrary
source = unreal.load_asset('/Game/Environment/TOD/DA_MainSet14_MMO_TOD')
assert source
path = '/Game/Environment/TOD/DA_MainSet31_MMO_TOD'
profile = unreal.load_asset(path)
if not profile:
    profile = library.duplicate_asset(source.get_path_name(), path)
assert profile
profile.set_editor_property('_settings', source.get_editor_property('_settings'))
profile.set_editor_property('_presentationMaterial', source.get_editor_property('_presentationMaterial'))
profile.set_editor_property('_daylightCurve', source.get_editor_property('_daylightCurve'))
assert library.save_loaded_asset(profile, False)
assert (root / 'Content/Environment/TOD/DA_MainSet31_MMO_TOD.uasset').is_file()
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.load_level('/Game/Levels/MainSet31_MMO')
controller = next(a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if isinstance(a, unreal.TimeOfDayController))
controller.set_editor_property('_profile', profile)
assert level.save_current_level()
report = {'profile': profile.get_path_name(), 'presentation': profile.get_editor_property('_presentationMaterial').get_path_name(),
          'settings_match_previous': dict(profile.get_editor_property('_settings')) == dict(source.get_editor_property('_settings')),
          'settings_count': len(profile.get_editor_property('_settings')), 'file_saved': True}
(root / 'Docs/Porting/MainSet31/tod-profile.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
assert report['settings_match_previous']
print('MAIN31_TOD_PROFILE_SAVED', report['settings_count'])
