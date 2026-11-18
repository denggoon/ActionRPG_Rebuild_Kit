"""편입한 배경 사본에 기존 MMO 플레이와 훈련 배치를 연결한다."""
import json
from pathlib import Path
import unreal

source = '/Game/Backgrounds/MainSet14/Main_set14'
project = Path(unreal.Paths.project_dir())
plan = json.loads((project/'Docs/Porting/MainSet14/migration-plan.json').read_text(encoding='utf-8'))
target = '/Game/Levels/MainSet14_MMO'
assets = unreal.EditorAssetLibrary
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assert level.load_level(target if assets.does_asset_exist(target) else source)
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode',unreal.load_asset('/Game/Ported/TestLevel/BP_TestLevelGameMode').generated_class())
actors = editor.get_all_level_actors()
for actor in actors:
    if actor.get_actor_label() in {'Meshy_SkeletalMesh_서윤_Import0001', '서윤_Import2'}:
        assert editor.destroy_actor(actor)
actors = editor.get_all_level_actors()
starts = [a for a in actors if isinstance(a,unreal.PlayerStart)]
if len(starts) == 2:
    high = max(starts,key=lambda a:a.get_actor_location().z)
    assert high.get_actor_location().z > 700
    assert editor.destroy_actor(high)
starts = [a for a in editor.get_all_level_actors() if isinstance(a,unreal.PlayerStart)]
assert len(starts) == 1
origin = starts[0].get_actor_location()
landscapes = [a for a in actors if isinstance(a,unreal.LandscapeProxy)]
assert len(landscapes) == 1
landscapes[0].set_editor_property('use_dynamic_material_instance',True)
mountains = [a for a in actors if a.get_actor_label() == 'Rocky-Mountain-8K-Texture_Import0005']
assert len(mountains) == 1
for component in mountains[0].get_components_by_class(unreal.StaticMeshComponent):
    component.set_collision_profile_name('Custom')
    component.set_collision_response_to_all_channels(unreal.CollisionResponseType.ECR_BLOCK)
    component.set_collision_response_to_channel(unreal.CollisionChannel.ECC_PAWN,unreal.CollisionResponseType.ECR_IGNORE)
rows = []
existing = [a for a in actors if isinstance(a,unreal.TrainingDummyActor)]
for i,(x,y) in enumerate([(400,0),(460,220),(460,440)]):
    name = 'TrainingDummy_'+str(i+1)
    dummy = next((a for a in existing if a.get_actor_label() == name),None)
    if not dummy:
        dummy = editor.spawn_actor_from_class(unreal.TrainingDummyActor,origin+unreal.Vector(x,y,0),unreal.Rotator(yaw=180))
        dummy.set_actor_label(name)
    placed = False
    for extra in [0,180,360,540]:
        dummy.set_actor_location(origin+unreal.Vector(x+extra,y,0),False,True)
        if dummy.snap_to_ground() and dummy.get_actor_location().z < origin.z-100:
            placed = True
            break
    assert placed, name
    rows.append({'name':name,'location':str(dummy.get_actor_location())})
assert unreal.EditorLoadingAndSavingUtils.save_map(world,target)
options = unreal.StaticMeshReductionOptions()
options.set_editor_property('auto_compute_lod_screen_size',False)
options.set_editor_property('reduction_settings',[
    unreal.StaticMeshReductionSettings(percent_triangles=1.0,screen_size=1.0),
    unreal.StaticMeshReductionSettings(percent_triangles=0.5,screen_size=0.25),
    unreal.StaticMeshReductionSettings(percent_triangles=0.25,screen_size=0.08)])
for name in ['SM_Tree_02','SM_Tree_03']:
    original = '/Game/StylizedProvencal/Meshes/'+name
    path = plan['mapping'].get(original, original)
    mesh = unreal.load_asset(path)
    assert mesh
    if path.startswith('/Game/Backgrounds/MainSet14/') and mesh.get_num_lods() == 1:
        assert unreal.EditorStaticMeshLibrary.set_lods(mesh,options) == 3
        assert assets.save_loaded_asset(mesh)
    assert mesh.get_num_lods() >= 1
registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
pending,visited,missing,plugin = [target],set(),[],[]
dependencies = unreal.AssetRegistryDependencyOptions(True,True,True,True,False)
while pending:
    package = pending.pop()
    if package in visited:
        continue
    visited.add(package)
    if package.startswith('/meshy/'):
        plugin.append(package)
    if package.startswith('/Game/'):
        if not assets.does_asset_exist(package):
            missing.append(package)
        pending.extend(str(d) for d in (registry.get_dependencies(package,dependencies) or []))
assert not missing, missing
assert not plugin, plugin
report = {'map':target,'actor_count':len(editor.get_all_level_actors()),'starts':len(starts),'training':rows,'game_dependencies':len([p for p in visited if p.startswith('/Game/')]),'missing':missing,'plugin_dependencies':plugin}
(Path(unreal.Paths.project_dir())/'Docs/Porting/MainSet14/integration.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('MAIN_SET14_INTEGRATED',report)

