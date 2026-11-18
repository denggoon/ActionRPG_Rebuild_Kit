"""편입할 원본 맵의 의존성과 배치를 읽고 원본 에셋은 저장하지 않는다."""
import json
from pathlib import Path
import unreal

output = Path('D:/Portfolio/UnrealProjects/MMO/Docs/Porting/MainSet08')
output.mkdir(parents=True, exist_ok=True)
registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
options = unreal.AssetRegistryDependencyOptions(True, True, True, True, False)
pending, visited, edges = ['/Game/Main_set08'], set(), {}
while pending:
    package = pending.pop()
    if package in visited:
        continue
    visited.add(package)
    if package.startswith('/Game/') or package.startswith('/meshy/'):
        edges[package] = [str(p) for p in registry.get_dependencies(package, options)]
        pending.extend(edges[package])
rows, missing = [], []
for package in sorted(visited):
    if not (package.startswith('/Game/') or package.startswith('/meshy/')):
        continue
    prefix = Path(unreal.Paths.project_content_dir()) if package.startswith('/Game/') else Path('C:/Program Files/Epic Games/UE_5.7/Engine/Plugins/Marketplace/meshy/Content')
    relative = package.split('/', 2)[2]
    file = next((prefix/(relative+ext) for ext in ['.uasset', '.umap'] if (prefix/(relative+ext)).exists()), None)
    if file:
        rows.append({'package':package, 'file':str(file), 'bytes':file.stat().st_size})
    else:
        missing.append(package)
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Main_set08')
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
def placement(actor):
    p = actor.get_actor_location()
    return {'name':actor.get_name(), 'label':actor.get_actor_label(), 'location':[p.x,p.y,p.z]}
data = {'root':'/Game/Main_set08', 'files':rows, 'missing':missing, 'edges':edges, 'other_packages':sorted(p for p in visited if not (p.startswith('/Game/') or p.startswith('/meshy/'))),
        'actor_count':len(actors), 'starts':[placement(a) for a in actors if isinstance(a,unreal.PlayerStart)],
        'landscapes':[placement(a) for a in actors if isinstance(a,unreal.LandscapeProxy)],
        'postprocess':[placement(a) for a in actors if isinstance(a,unreal.PostProcessVolume)],
        'skeletal_actors':[dict(placement(a), meshes=[str(c.get_editor_property('skeletal_mesh').get_path_name()) for c in a.get_components_by_class(unreal.SkeletalMeshComponent) if c.get_editor_property('skeletal_mesh')]) for a in actors if a.get_components_by_class(unreal.SkeletalMeshComponent)]}
(output/'source-dependencies.json').write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding='utf-8')
print('BACKGROUND_SOURCE_INSPECTED', len(rows), missing, data['starts'])
