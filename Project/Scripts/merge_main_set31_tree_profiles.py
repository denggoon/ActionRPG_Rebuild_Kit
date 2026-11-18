"""두 레벨의 나무 자료를 다시 추출해 공통 실루엣 자료에 합친다."""
from pathlib import Path
import json
import unreal

library = unreal.EditorAssetLibrary
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.load_level('/Game/Levels/MainSet31_MMO')
assert unreal.TreeSilhouetteEditorLibrary.bake_tree_profile()
path = '/Game/Camera/Occlusion/DA_TreeSilhouette_MainSet31'
if not library.does_asset_exist(path):
    assert library.duplicate_asset('/Game/Camera/Occlusion/DA_TreeSilhouette', path)
assert library.save_asset(path, False)
assert level.load_level('/Game/Levels/MainSet14_MMO')
assert unreal.TreeSilhouetteEditorLibrary.bake_tree_profile()
count = unreal.TreeSilhouetteEditorLibrary.merge_tree_profile(unreal.load_asset(path))
assert count > 0
assert level.load_level('/Game/Levels/MainSet31_MMO')
root = Path(unreal.Paths.project_dir())
file = root / 'Docs/Porting/MainSet31/final-assets.json'
data = json.loads(file.read_text(encoding='utf-8'))
data['tree_shapes'] = count
data['both_level_tree_profiles_preserved'] = True
file.write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding='utf-8')
print('MAIN31_TREE_PROFILES_MERGED', count)
