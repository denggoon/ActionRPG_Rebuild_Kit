"""원본 맵의 의존성과 배치를 조사하고 원본 에셋은 저장하지 않는다."""
import json
from pathlib import Path
import unreal

output = Path('D:/Portfolio/UnrealProjects/MMO/Docs/Porting/MainSet14')
output.mkdir(parents=True, exist_ok=True)
registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
options = unreal.AssetRegistryDependencyOptions(True, True, True, True, False)
pending, visited, edges = ['/Game/Main_set14'], set(), {}
prefixes = {'/Game/': Path(unreal.Paths.project_content_dir()), '/meshy/': Path('C:/Program Files/Epic Games/UE_5.7/Engine/Plugins/Marketplace/meshy/Content')}
while pending:
    package = pending.pop()
    if package in visited:
        continue
    visited.add(package)
    if any(package.startswith(prefix) for prefix in prefixes):
        edges[package] = [str(p) for p in registry.get_dependencies(package, options)]
        pending.extend(edges[package])
rows, missing = [], []
for package in sorted(visited):
    prefix = next((p for p in prefixes if package.startswith(p)), None)
    if not prefix:
        continue
    relative = package[len(prefix):]
    file = next((prefixes[prefix]/(relative+ext) for ext in ['.uasset', '.umap'] if (prefixes[prefix]/(relative+ext)).exists()), None)
    if file:
        rows.append({'package': package, 'file': str(file), 'bytes': file.stat().st_size})
    else:
        missing.append(package)
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Main_set14')
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
def placement(actor):
    transform = actor.get_actor_transform()
    p, r, s = transform.translation, transform.rotation.rotator(), transform.scale3d
    return {'name':actor.get_name(), 'label':actor.get_actor_label(), 'class':actor.get_class().get_path_name(), 'location':[p.x,p.y,p.z], 'rotation':[r.pitch,r.yaw,r.roll], 'scale':[s.x,s.y,s.z]}
interesting = []
for actor in actors:
    meshes = [c.static_mesh.get_path_name() for c in actor.get_components_by_class(unreal.StaticMeshComponent) if c.static_mesh]
    if isinstance(actor, unreal.PlayerStart) or isinstance(actor, unreal.LandscapeProxy) or any('gate' in m.lower() or 'mountain' in m.lower() for m in meshes):
        interesting.append(dict(placement(actor), meshes=meshes))
data = {'root':'/Game/Main_set14','files':rows,'missing':missing,'edges':edges,'other_packages':sorted(p for p in visited if not any(p.startswith(prefix) for prefix in prefixes)),
    'actor_count':len(actors),'placements':interesting,'skeletal_actors':[placement(a) for a in actors if a.get_components_by_class(unreal.SkeletalMeshComponent)]}
(output/'source-dependencies.json').write_text(json.dumps(data,ensure_ascii=False,indent=2),encoding='utf-8')
foliage = []
for actor in actors:
    for component in actor.get_components_by_class(unreal.InstancedStaticMeshComponent):
        if component.static_mesh:
            foliage.append({'mesh': component.static_mesh.get_name(), 'instances': component.get_instance_count()})
(output/'source-foliage.json').write_text(json.dumps(foliage,ensure_ascii=False,indent=2),encoding='utf-8')
(output/'source-placements.json').write_text(json.dumps([placement(actor) for actor in actors],ensure_ascii=False,indent=2),encoding='utf-8')
print('MAIN_SET14_SOURCE_INSPECTED', len(rows), missing, interesting)
