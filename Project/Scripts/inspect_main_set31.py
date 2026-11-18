"""원본 배경과 현재 MMO의 연결 정보를 저장 없이 조사한다."""
import json
from pathlib import Path
import unreal

root = Path('D:/Portfolio/UnrealProjects/MMO')
output = root / 'Docs/Porting/MainSet31'
output.mkdir(parents=True, exist_ok=True)
current = '-InspectMMO' in unreal.SystemLibrary.get_command_line()
package = '/Game/Levels/MainSet14_MMO' if current else '/Game/Main_set31'
registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
options = unreal.AssetRegistryDependencyOptions(True, True, True, True, False)
pending, visited, edges = [package], set(), {}
while pending:
    path = pending.pop()
    if path in visited:
        continue
    visited.add(path)
    if path.startswith(('/Game/', '/meshy/', '/Tripo3DUEBridge/')):
        edges[path] = [str(d) for d in registry.get_dependencies(path, options)]
        pending.extend(edges[path])
files, missing = [], []
for path in sorted(edges):
    if path.startswith('/Game/'):
        prefix = Path(unreal.Paths.project_content_dir())
        relative = path.removeprefix('/Game/')
    elif path.startswith('/meshy/'):
        prefix = Path('C:/Program Files/Epic Games/UE_5.7/Engine/Plugins/Marketplace/meshy/Content')
        relative = path.removeprefix('/meshy/')
    else:
        missing.append(path)
        continue
    file = next((prefix / (relative + ext) for ext in ['.umap', '.uasset'] if (prefix / (relative + ext)).exists()), None)
    if file:
        files.append({'package': path, 'file': str(file), 'bytes': file.stat().st_size})
    else:
        missing.append(path)
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(package)
editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
actors = editor.get_all_level_actors()

def object_path(value):
    return value.get_path_name() if value else None

def serial(value):
    if isinstance(value, unreal.Object):
        return object_path(value)
    if isinstance(value, (str, bool, float, int)) or value is None:
        return value
    if hasattr(value, 'to_tuple'):
        return list(value.to_tuple())
    try:
        return [serial(item) for item in value]
    except TypeError:
        return str(value)

rows = []
for actor in actors:
    row = {'name': actor.get_name(), 'label': actor.get_actor_label(), 'class': actor.get_class().get_path_name(),
           'location': serial(actor.get_actor_location()), 'rotation': serial(actor.get_actor_rotation()),
           'scale': serial(actor.get_actor_scale3d()), 'tags': [str(t) for t in actor.tags],
           'editor_only': actor.get_editor_property('is_editor_only_actor'), 'meshes': []}
    for component in actor.get_components_by_class(unreal.MeshComponent):
        mesh = getattr(component, 'static_mesh', None) or getattr(component, 'skeletal_mesh_asset', None)
        row['meshes'].append({'name': component.get_name(), 'mesh': object_path(mesh),
                              'materials': [object_path(m) for m in component.get_materials()],
                              'instances': component.get_instance_count() if isinstance(component, unreal.InstancedStaticMeshComponent) else None})
    if current and actor.get_class().get_name() in ('AmbientNpcActor', 'TimeOfDayController', 'TrainingDummyActor'):
        props = {}
        names = ['_seated', '_greetings', '_profile', '_sun', '_skyLight', '_fog', '_skySphere', '_postProcess', '_nightLights', '_nightWindows', '_houseWindows']
        for name in names:
            try:
                props[name] = serial(actor.get_editor_property(name))
            except Exception:
                pass
        row['properties'] = props
        if actor.get_class().get_name() == 'AmbientNpcActor':
            mesh = actor.get_editor_property('_mesh')
            row['animation'] = object_path(mesh.anim_class)
            row['relative_mesh_transform'] = mesh.get_relative_transform().export_text()
    rows.append(row)
report = {'map': package, 'files': files, 'edges': edges, 'missing': missing, 'actor_count': len(actors), 'actors': rows,
          'python_api': {name: str(getattr(unreal.EditorActorSubsystem, name).__doc__) for name in ('duplicate_actors','copy_actors_to_clipboard','paste_actors') if hasattr(unreal.EditorActorSubsystem,name)}}
(output / ('current.json' if current else 'source.json')).write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('MAIN31_INSPECTED', package, len(files), 'missing', missing, 'actors', len(actors))
