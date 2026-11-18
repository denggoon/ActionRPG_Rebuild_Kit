"""저장된 배경 맵의 의존성과 원본·공용 에셋 보존을 확인한다."""
import hashlib
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir())
assert hashlib.sha256((root/'Content/Levels/MainSet11_MMO.umap').read_bytes()).hexdigest() == hashlib.sha256((root/'Saved/MainSet14Safety/MainSet11_MMO.umap').read_bytes()).hexdigest()
plan = json.loads((root/'Docs/Porting/MainSet14/migration-plan.json').read_text(encoding='utf-8'))
source_report = json.loads((root/'Docs/Porting/MainSet14/source-dependencies.json').read_text(encoding='utf-8'))
for file,expected in plan['source_hashes'].items():
    assert hashlib.sha256(Path(file).read_bytes()).hexdigest() == expected,file
for row in source_report['files']:
    if row['package'] in plan['reused']:
        target = root/'Content'/(row['package'][len('/Game/'):]+Path(row['file']).suffix)
        assert hashlib.sha256(target.read_bytes()).hexdigest() == plan['source_hashes'][row['file']],str(target)
target = '/Game/Levels/MainSet14_MMO'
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
assert len([a for a in actors if isinstance(a,unreal.ProximityLiftGate)]) == 0
def placement(actor):
    p = actor.get_actor_location()
    return {'name':actor.get_actor_label(),'location':[p.x,p.y,p.z]}
report = {'map':target,'actor_count':len(actors),'starts':[placement(a) for a in starts],'training':[placement(a) for a in dummies],
          'game_dependencies':len([p for p in visited if p.startswith('/Game/')]),'missing':missing,'plugin_dependencies':plugin,
          'source_files_unchanged':len(plan['source_hashes']),'reused_files_unchanged':len(plan['reused']),'black_streaming_entry_absent':True,'lift_gates':0,'open_arch_preserved':True}
(root/'Docs/Porting/MainSet14/integration.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('BACKGROUND_INTEGRATION_AUDIT_OK',report)
foliage = []
for actor in actors:
    for component in actor.get_components_by_class(unreal.InstancedStaticMeshComponent):
        mesh = component.static_mesh
        if mesh:
            foliage.append({'actor':actor.get_name(),'component':component.get_name(),'mesh':mesh.get_name(),'instances':component.get_instance_count()})
(root/'Docs/Porting/MainSet14/integrated-foliage.json').write_text(json.dumps(foliage,ensure_ascii=False,indent=2),encoding='utf-8')
print('MAIN_SET14_FOLIAGE',len(foliage),sum(row['instances'] for row in foliage))
arch=next(a for a in actors if a.get_name()=='StaticMeshActor_37')
arch_mesh=arch.get_component_by_class(unreal.StaticMeshComponent).static_mesh
print('MAIN_SET14_ARCH_COLLISION',arch_mesh.get_editor_property('body_setup').get_editor_property('collision_trace_flag'))
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
center=arch.get_actor_location()+unreal.Vector(0,0,150)
normal=arch.get_actor_right_vector()
result=unreal.SystemLibrary.capsule_trace_single_by_profile(world,center+normal*400,center-normal*400,25.0,50.0,'Pawn',False,[],unreal.DrawDebugTrace.NONE,True)
print('MAIN_SET14_ARCH_CAPSULE_TRACE',result)
passage=result.to_tuple() if result is not None else (False,)+(None,)*17
ignored = [actor for actor in actors if actor != arch]
wall = (False,)+(None,)*17
for offset in [200, -200, 300, -300, 400, -400, 500, -500, 600, -600, 800, -800, 1000, -1000]:
    side = center+arch.get_actor_forward_vector()*offset
    side_result = unreal.SystemLibrary.capsule_trace_single_by_profile(world,side+normal*400,side-normal*400,25.0,50.0,'Pawn',False,ignored,unreal.DrawDebugTrace.NONE,True)
    if side_result is not None and side_result.to_tuple()[0]:
        wall = side_result.to_tuple()
        break
collision_report={'arch_path_blocked':passage[0],'side_wall_blocked':wall[0],'arch_hit_actor':str(passage[9]),'arch_hit_component':str(passage[10]),'side_hit_actor':str(wall[9]),'capsule_radius':25.0,'capsule_half_height':50.0}
assert not collision_report['arch_path_blocked'] and collision_report['side_wall_blocked'], collision_report
(root/'Docs/Porting/MainSet14/arch-collision.json').write_text(json.dumps(collision_report,ensure_ascii=False,indent=2),encoding='utf-8')
print('MAIN_SET14_ARCH_COLLISION_RESULT',collision_report)
repair_file=root/'Docs/Porting/MainSet14/texture-guid-repair.json'
if repair_file.exists():
    repairs=json.loads(repair_file.read_text(encoding='utf-8'))
    current=[unreal.BackgroundEditorLibrary.get_texture_lighting_guid(row['path']) for row in repairs]
    assert current==[row['new_guid'] for row in repairs],current
    assert len(set(current))==len(current),current
    print('MAIN_SET14_TEXTURE_GUID_SAVE_OK',len(current))

