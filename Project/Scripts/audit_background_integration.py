"""저장된 배경 맵의 의존성과 원본·공용 에셋 보존을 확인한다."""
import hashlib
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir())
plan = json.loads((root/'Docs/Porting/MainSet08/migration-plan.json').read_text(encoding='utf-8'))
source_report = json.loads((root/'Docs/Porting/MainSet08/source-dependencies.json').read_text(encoding='utf-8'))
for file,expected in plan['source_hashes'].items():
    assert hashlib.sha256(Path(file).read_bytes()).hexdigest() == expected,file
for row in source_report['files']:
    if row['package'] in plan['reused']:
        target = root/'Content'/(row['package'][len('/Game/'):]+Path(row['file']).suffix)
        assert hashlib.sha256(target.read_bytes()).hexdigest() == plan['source_hashes'][row['file']],str(target)
target = '/Game/Levels/MainSet08_MMO'
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(target)
assert unreal.BackgroundEditorLibrary.exclude_current_level_texture_from_streaming('/Engine/EngineResources/Black.Black') == 0
registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
options = unreal.AssetRegistryDependencyOptions(True,True,True,True,False)
pending,visited,missing,plugin = [target],set(),[],[]
while pending:
    package = pending.pop()
    if package in visited:
        continue
    visited.add(package)
    if package.startswith('/meshy/'):
        plugin.append(package)
    if package.startswith('/Game/'):
        if not unreal.EditorAssetLibrary.does_asset_exist(package):
            missing.append(package)
        pending.extend(str(d) for d in (registry.get_dependencies(package,options) or []))
assert not missing and not plugin,(missing,plugin)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
starts = [a for a in actors if isinstance(a,unreal.PlayerStart)]
dummies = [a for a in actors if isinstance(a,unreal.TrainingDummyActor)]
assert len(starts) == 1 and len(dummies) == 3
def placement(actor):
    p = actor.get_actor_location()
    return {'name':actor.get_actor_label(),'location':[p.x,p.y,p.z]}
report = {'map':target,'actor_count':len(actors),'starts':[placement(a) for a in starts],'training':[placement(a) for a in dummies],
          'game_dependencies':len([p for p in visited if p.startswith('/Game/')]),'missing':missing,'plugin_dependencies':plugin,
          'source_files_unchanged':len(plan['source_hashes']),'reused_files_unchanged':len(plan['reused']),'black_streaming_entry_absent':True}
(root/'Docs/Porting/MainSet08/integration.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('BACKGROUND_INTEGRATION_AUDIT_OK',report)
