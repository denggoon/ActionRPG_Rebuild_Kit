"""원본 UV와 면을 보존하며 나무 문을 성벽에서 분리한다."""
import bpy, bmesh, json
from pathlib import Path

bpy.ops.wm.open_mainfile(filepath='D:/Portfolio/UnrealProjects/MMO/Saved/GateOriginal.blend')
texture = bpy.data.images.load('D:/Portfolio/UnrealProjects/MMO/Saved/GateBaseColor.png')
pixels = list(texture.pixels)
width, height = texture.size
obj = max((o for o in bpy.data.objects if o.type == 'MESH'), key=lambda o: len(o.data.vertices))
uvs = obj.data.uv_layers.active.data

def wood(uv):
    x = min(width-1, max(0, int(uv.x*width)))
    y = min(height-1, max(0, int(uv.y*height)))
    r,g,b = pixels[(y*width+x)*4:(y*width+x)*4+3]
    return r > g*1.55 and r > b*2.1

door_faces = set()
for face in obj.data.polygons:
    points = [obj.matrix_world @ obj.data.vertices[i].co for i in face.vertices]
    center = sum(points, points[0]*0)/len(points)
    uv = sum((uvs[i].uv for i in face.loop_indices), uvs[face.loop_indices[0]].uv*0)/len(face.loop_indices)
    inside = -.242 < center.x < .179 and (center.z < -.228 or ((center.x+.0315)/.2105)**2 + ((center.z+.228)/.207)**2 < 1.0)
    if center.z < -.01 and (inside or (-.255 < center.x < .205 and wood(uv))):
        door_faces.add(face.index)

# 나무의 금속 장식처럼 색상만으로 빠진 내부 조각을 함께 이동한다.
bm = bmesh.new()
bm.from_mesh(obj.data)
bm.faces.ensure_lookup_table()
remaining = set(f for f in bm.faces if f.index not in door_faces)
groups = []
while remaining:
    pending = [remaining.pop()]
    group = []
    while pending:
        face = pending.pop()
        group.append(face.index)
        for edge in face.edges:
            for neighbor in edge.link_faces:
                if neighbor in remaining:
                    remaining.remove(neighbor)
                    pending.append(neighbor)
    groups.append(group)
wall = max(groups, key=len)
for group in groups:
    if group is not wall:
        door_faces.update(group)
bm.free()

report = {'totalFaces': len(obj.data.polygons), 'doorFaces': len(door_faces)}
for name, keep_door in [('SM_GateFrame', False), ('SM_GateDoor', True)]:
    part = obj.copy()
    part.data = obj.data.copy()
    bpy.context.collection.objects.link(part)
    part.name = name
    bm = bmesh.new()
    bm.from_mesh(part.data)
    bm.faces.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if (f.index in door_faces) != keep_door], context='FACES')
    bm.to_mesh(part.data)
    bm.free()
    points = [part.matrix_world @ v.co for v in part.data.vertices if len(v.co) > 0]
    used = set(i for p in part.data.polygons for i in p.vertices)
    points = [part.matrix_world @ part.data.vertices[i].co for i in used]
    report[name] = {'min':[min(p[k] for p in points) for k in range(3)], 'max':[max(p[k] for p in points) for k in range(3)], 'faces':len(part.data.polygons)}
    bpy.ops.object.select_all(action='DESELECT')
    part.select_set(True)
    bpy.context.view_layer.objects.active = part
    if keep_door:
        minimum, maximum = report[name]['min'], report[name]['max']
        bpy.ops.mesh.primitive_cube_add(size=1, location=[(minimum[k]+maximum[k])*.5 for k in range(3)])
        collision = bpy.context.object
        collision.name = 'UCX_SM_GateDoor_00'
        collision.scale = [(maximum[k]-minimum[k]) for k in range(3)]
        collision.hide_render = True
        part.select_set(True)
    bpy.ops.export_scene.fbx(filepath=f'D:/Portfolio/UnrealProjects/MMO/Saved/{name}.fbx', use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', add_leaf_bones=False, axis_forward='-Y', axis_up='Z')
obj.hide_render = True
obj.hide_viewport = True
Path('D:/Portfolio/UnrealProjects/MMO/Saved/GateSeparation.json').write_text(json.dumps(report,indent=2))
bpy.ops.wm.save_as_mainfile(filepath='D:/Portfolio/UnrealProjects/MMO/Saved/GateSeparated.blend')
print(json.dumps(report))
