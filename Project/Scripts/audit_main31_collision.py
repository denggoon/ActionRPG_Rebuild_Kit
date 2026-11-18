"""레벨과 에셋을 저장하지 않고 충돌 설정과 동일 좌표의 통과 여부를 비교한다."""
import json
import math
from pathlib import Path
import unreal

root = Path('D:/Portfolio/UnrealProjects/MMO')
output = root / 'Docs/Porting/MainSet31/CollisionAudit'
if '-CollisionRepaired' in unreal.SystemLibrary.get_command_line():
    output = output / 'Repaired'
actual_capsule = '-CollisionActualCapsule' in unreal.SystemLibrary.get_command_line()
if actual_capsule:
    output = output / 'ActualCapsule'
radius, half_height = (48.0, 138.0) if actual_capsule else (30.0, 50.0)
output.mkdir(parents=True, exist_ok=True)
source_mode = '-CollisionSource' in unreal.SystemLibrary.get_command_line()
maps = ['/Game/Main_set31'] if source_mode else ['/Game/Levels/MainSet14_MMO', '/Game/Levels/MainSet31_MMO']
editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

def vector(value):
    return [round(value.x, 3), round(value.y, 3), round(value.z, 3)]

def prop(obj, name, fallback=None):
    try:
        return obj.get_editor_property(name)
    except Exception:
        return fallback

def enum(value):
    return str(value).split('.')[-1]

def hit_row(hit):
    if not hit:
        return None
    values = hit.to_tuple()
    if not values[0]:
        return None
    actor, component = values[9], values[10]
    mesh = getattr(component, 'static_mesh', None) if component else None
    return {'actor': actor.get_name() if actor else None, 'label': actor.get_actor_label() if actor else None,
            'component': component.get_name() if component else None, 'mesh': mesh.get_path_name() if mesh else None,
            'point': vector(values[5]), 'distance': round(values[3], 2), 'overlap': bool(values[1])}

for map_path in maps:
    assert level.load_level(map_path)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    actors = list(editor.get_all_level_actors())
    # 비동기 메시 준비가 끝난 실제 충돌 상태를 검사한다.
    ready_meshes = {c.static_mesh for a in actors for c in a.get_components_by_class(unreal.StaticMeshComponent) if c.static_mesh}
    for ready_mesh in ready_meshes:
        ready_mesh.get_num_sections(0)
    rows, meshes = [], {}
    for actor in actors:
        for component in actor.get_components_by_class(unreal.StaticMeshComponent):
            mesh = component.static_mesh
            if not mesh:
                continue
            path = mesh.get_path_name()
            if path not in meshes:
                body = prop(mesh, 'body_setup')
                aggregate = prop(body, 'agg_geom') if body else None
                shapes = {}
                for name in ['box_elems', 'sphere_elems', 'sphyl_elems', 'convex_elems']:
                    values = prop(aggregate, name, []) if aggregate else []
                    shapes[name] = len(values)
                convex = []
                for shape in prop(aggregate, 'convex_elems', []) if aggregate else []:
                    points = prop(shape, 'vertex_data', [])
                    if points:
                        convex.append({'vertices': len(points), 'minimum': [round(min(getattr(p, axis) for p in points), 2) for axis in ('x','y','z')],
                                       'maximum': [round(max(getattr(p, axis) for p in points), 2) for axis in ('x','y','z')]})
                meshes[path] = {'name': mesh.get_name(), 'trace': enum(prop(body, 'collision_trace_flag')),
                                'shapes': shapes, 'convex_bounds': convex, 'extent': vector(mesh.get_bounds().box_extent)}
            minimum, maximum = component.get_local_bounds()
            transform = component.get_world_transform()
            corners = [unreal.MathLibrary.transform_location(transform, unreal.Vector(x,y,z)) for x in (minimum.x,maximum.x) for y in (minimum.y,maximum.y) for z in (minimum.z,maximum.z)]
            rows.append({'actor': actor.get_name(), 'label': actor.get_actor_label(), 'component': component.get_name(), 'mesh': path,
                         'enabled': enum(component.get_collision_enabled()), 'pawn': enum(component.get_collision_response_to_channel(unreal.CollisionChannel.ECC_PAWN)),
                         'profile': str(component.get_collision_profile_name()), 'actor_collision': actor.get_actor_enable_collision(),
                         'editor_only': bool(prop(actor, 'is_editor_only_actor', False)), 'location': vector(actor.get_actor_location()),
                         'minimum': [round(min(getattr(p, axis) for p in corners),2) for axis in ('x','y','z')],
                         'maximum': [round(max(getattr(p, axis) for p in corners),2) for axis in ('x','y','z')],
                         'instances': component.get_instance_count() if isinstance(component, unreal.InstancedStaticMeshComponent) else None})
    result = {'map': map_path, 'components': rows, 'meshes': meshes, 'capsule_radius': radius, 'capsule_half_height': half_height}
    if not source_mode:
        landscape = [a for a in actors if isinstance(a, unreal.LandscapeProxy)]
        ground_ignore = [a for a in actors if a not in landscape]
        nodes = []
        positions = {(x,y) for x in range(-16000,-1999,400) for y in range(-11000,-999,400)}
        positions |= {(x,y) for x in range(-20000,24001,1600) for y in range(-16000,24001,1600)}
        for x,y in sorted(positions):
            ground = unreal.SystemLibrary.line_trace_single_by_profile(world, unreal.Vector(x,y,8000), unreal.Vector(x,y,-5000), 'Pawn', True, ground_ignore, unreal.DrawDebugTrace.NONE, True)
            values = ground.to_tuple() if ground else None
            if not values or not values[0]:
                continue
            z = values[5].z
            start = unreal.Vector(x,y,z+half_height+2)
            end = start + unreal.Vector(0,0,.1)
            hits = []
            for complex_trace in [False, True]:
                hits.append(hit_row(unreal.SystemLibrary.capsule_trace_single_by_profile(world, start,end,radius,half_height,'Pawn',complex_trace,landscape,unreal.DrawDebugTrace.NONE,True)))
            nodes.append({'x':x,'y':y,'z':round(z,2),'simple':hits[0],'complex':hits[1]})
        result['nodes'] = nodes
        # 이전 검증과 동일한 성문 중심을 실제 PC 캡슐 크기로 조사한다.
        arch = next((a for a in actors if a.get_name() == 'StaticMeshActor_37'),None)
        if arch:
            center = arch.get_actor_location() + unreal.Vector(0,0,max(150,half_height+2))
            normal = arch.get_actor_right_vector()
            result['gate_probe'] = {str(flag): hit_row(unreal.SystemLibrary.capsule_trace_single_by_profile(world,center+normal*400,center-normal*400,radius,half_height,'Pawn',flag,landscape,unreal.DrawDebugTrace.NONE,True)) for flag in (False,True)}
    name = 'source31' if source_mode else map_path.rsplit('/',1)[1]
    (output / (name+'.json')).write_text(json.dumps(result, ensure_ascii=False, indent=2), encoding='utf-8')
    print('COLLISION_AUDIT', name, 'components',len(rows),'meshes',len(meshes),'nodes',len(result.get('nodes',[])))
print('COLLISION_AUDIT_DONE')

