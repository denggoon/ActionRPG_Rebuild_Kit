"""독립 작업 사본에서 배경 에셋 경로를 변경하고 참조를 함께 저장한다."""
import json
from pathlib import Path
import unreal

stage = Path(unreal.Paths.project_dir())
plan = json.loads((stage/'plan.json').read_text(encoding='utf-8'))
registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assert level.load_level('/Game/Main_set14')
removed = 0
for actor in editor.get_all_level_actors():
    if actor.get_actor_label() in {'Meshy_SkeletalMesh_서윤_Import0001', '서윤_Import2'}:
        assert editor.destroy_actor(actor)
        removed += 1
target_map = plan['mapping']['/Game/Main_set14']
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
assert unreal.EditorLoadingAndSavingUtils.save_map(world,target_map)
jobs = []
for source, target in plan['mapping'].items():
    if source == '/Game/Main_set14':
        continue
    asset = unreal.load_asset(source)
    assert asset, source
    folder, name = target.rsplit('/',1)
    jobs.append(unreal.AssetRenameData(asset,folder,name))
assert unreal.AssetToolsHelpers.get_asset_tools().rename_assets(jobs), '경로 변경 실패'
for target in plan['mapping'].values():
    assert unreal.EditorAssetLibrary.save_asset(target,only_if_is_dirty=False), target
assert level.save_current_level()
registry.search_all_assets(True)
options = unreal.AssetRegistryDependencyOptions(True,True,True,True,False)
dependencies = {p:[str(d) for d in (registry.get_dependencies(p,options) or [])] for p in plan['mapping'].values()}
invalid = [(p,d) for p,ds in dependencies.items() for d in ds if (d.startswith('/Game/') and d not in plan['mapping'].values() and d not in plan['reused']) or d.startswith('/meshy/')]
assert not invalid, invalid
(stage/'result.json').write_text(json.dumps({'dependencies':dependencies,'removed_test_characters':removed},ensure_ascii=False,indent=2),encoding='utf-8')
print('BACKGROUND_MIGRATION_DONE',len(jobs))

