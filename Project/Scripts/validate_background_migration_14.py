"""다시 실행한 작업 사본에서 저장된 참조를 확인한다."""
import json
from pathlib import Path
import unreal

stage = Path(unreal.Paths.project_dir())
plan = json.loads((stage/'plan.json').read_text(encoding='utf-8'))
registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(plan['mapping']['/Game/Main_set14'])
options = unreal.AssetRegistryDependencyOptions(True,True,True,True,False)
dependencies = {p:[str(d) for d in (registry.get_dependencies(p,options) or [])] for p in plan['mapping'].values()}
invalid = [(p,d) for p,ds in dependencies.items() for d in ds if (d.startswith('/Game/') and d not in plan['mapping'].values() and d not in plan['reused']) or d.startswith('/meshy/')]
assert not invalid, invalid
assert all(unreal.EditorAssetLibrary.does_asset_exist(p) for p in plan['mapping'].values())
remaining = [actor for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
             if actor.get_actor_label() in {'Meshy_SkeletalMesh_서윤_Import0001', '서윤_Import2'}]
(stage/'result.json').write_text(json.dumps({'dependencies':dependencies,'removed_test_characters':2-len(remaining)},ensure_ascii=False,indent=2),encoding='utf-8')
print('BACKGROUND_MIGRATION_DONE',len(dependencies))

