"""작업 사본을 다시 열어 새 배경의 저장된 참조를 검사한다."""
import json
from pathlib import Path
import unreal

stage = Path(unreal.Paths.project_dir())
plan = json.loads((stage / 'plan.json').read_text(encoding='utf-8'))
registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(plan['mapping']['/Game/Main_set31'])
options = unreal.AssetRegistryDependencyOptions(True, True, True, True, False)
dependencies = {p: [str(d) for d in (registry.get_dependencies(p, options) or [])] for p in plan['mapping'].values()}
allowed = set(plan['mapping'].values()) | set(plan['reused'])
invalid = [(p, d) for p, ds in dependencies.items() for d in ds if (d.startswith('/Game/') and d not in allowed) or d.startswith(('/meshy/', '/Tripo3DUEBridge/'))]
assert not invalid, invalid
assert all(unreal.EditorAssetLibrary.does_asset_exist(p) for p in plan['mapping'].values())
(stage / 'result.json').write_text(json.dumps({'dependencies': dependencies, 'invalid': invalid}, ensure_ascii=False, indent=2), encoding='utf-8')
print('MAIN31_MIGRATION_VERIFIED', len(dependencies))
