"""작업 사본에서 새 배경의 에셋 경로와 참조를 함께 갱신한다."""
import json
from pathlib import Path
import unreal

stage = Path(unreal.Paths.project_dir())
plan = json.loads((stage / 'plan.json').read_text(encoding='utf-8'))
registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.load_level('/Game/Main_set31')
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
assert unreal.EditorLoadingAndSavingUtils.save_map(world, plan['mapping']['/Game/Main_set31'])
jobs = []
for source, target in plan['mapping'].items():
    if source == '/Game/Main_set31':
        continue
    asset = unreal.load_asset(source)
    assert asset, source
    folder, name = target.rsplit('/', 1)
    jobs.append(unreal.AssetRenameData(asset, folder, name))
assert unreal.AssetToolsHelpers.get_asset_tools().rename_assets(jobs)
for target in plan['mapping'].values():
    assert unreal.EditorAssetLibrary.save_asset(target, only_if_is_dirty=False), target
assert level.save_current_level()
registry.search_all_assets(True)
options = unreal.AssetRegistryDependencyOptions(True, True, True, True, False)
dependencies = {p: [str(d) for d in (registry.get_dependencies(p, options) or [])] for p in plan['mapping'].values()}
allowed = set(plan['mapping'].values()) | set(plan['reused'])
invalid = [(p, d) for p, ds in dependencies.items() for d in ds if (d.startswith('/Game/') and d not in allowed) or d.startswith(('/meshy/', '/Tripo3DUEBridge/'))]
assert not invalid, invalid
(stage / 'result.json').write_text(json.dumps({'dependencies': dependencies}, ensure_ascii=False, indent=2), encoding='utf-8')
print('MAIN31_MIGRATION_SAVED', len(jobs))
