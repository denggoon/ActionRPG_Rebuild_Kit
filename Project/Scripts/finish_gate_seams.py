"""접힌 절단 구간을 각각 닫아 성문의 안쪽 면을 마감한다."""
import bpy, bmesh, json, math
from pathlib import Path
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from mathutils.geometry import barycentric_transform

root = Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.wm.open_mainfile(filepath=str(root/'SourceArt/Environment/Gates/GateSeparatedUnfinished.blend'))
obj = bpy.data.objects['SM_GateFrame']
mesh = obj.data
mesh.calc_loop_triangles()
positions = [obj.matrix_world @ v.co for v in mesh.vertices]
triangles = [tuple(t.vertices) for t in mesh.loop_triangles]
source_uv = [[Vector((mesh.uv_layers.active.data[i].uv.x, mesh.uv_layers.active.data[i].uv.y, 0)) for i in t.loops] for t in mesh.loop_triangles]
tree = BVHTree.FromPolygons(positions, triangles, all_triangles=True)
bm = bmesh.new()
bm.from_mesh(mesh)
for vertex in list(bm.verts):
    boundary_edges = [e for e in vertex.link_edges if e.is_boundary]
    if len(boundary_edges) > 2:
        bmesh.utils.vert_separate(vertex, boundary_edges)
remaining = set(e for e in bm.edges if e.is_boundary)
groups = []
while remaining:
    pending=[remaining.pop()]
    group=[]
    while pending:
        edge=pending.pop()
        group.append(edge)
        for vertex in edge.verts:
            for other in vertex.link_edges:
                if other in remaining:
                    remaining.remove(other)
                    pending.append(other)
    groups.append(group)
small=[e for group in groups if len(group)<50 for e in group]
filled=bmesh.ops.holes_fill(bm,edges=small,sides=0)['faces']
new_faces=list(bmesh.ops.triangulate(bm,faces=filled)['faces'])

# 각각의 절단 경계는 문 둘레를 왕복하는 U자 모양이다.
# 같은 높이와 둘레 위치에 있는 두 경계를 이어 통로를 가로막지 않는다.
profile=[Vector((-.258,-.501)),Vector((-.258,-.228))]
profile += [Vector((-.0305+.2275*math.cos(math.pi*(1-i/96)), -.228+.214*math.sin(math.pi*(1-i/96)))) for i in range(1,97)]
profile.append(Vector((.197,-.501)))
lengths=[0.0]
for a,b in zip(profile,profile[1:]):
    lengths.append(lengths[-1]+(b-a).length)

def nearest_parameter(point):
    choices=[]
    for index,(a,b) in enumerate(zip(profile,profile[1:])):
        direction=b-a
        fraction=max(0,min(1,(point-a).dot(direction)/direction.length_squared))
        choices.append(((point-a-direction*fraction).length_squared,lengths[index]+direction.length*fraction))
    return min(choices)[1]

def profile_point(parameter):
    for index in range(len(profile)-1):
        if parameter<=lengths[index+1] or index==len(profile)-2:
            fraction=(parameter-lengths[index])/(lengths[index+1]-lengths[index])
            return profile[index].lerp(profile[index+1],max(0,min(1,fraction)))

for group in groups:
    if len(group)<50:
        continue
    vertices=set(v for e in group for v in e.verts)
    adjacency={v:[] for v in vertices}
    for edge in group:
        a,b=edge.verts
        adjacency[a].append(b)
        adjacency[b].append(a)
    assert all(len(row)==2 for row in adjacency.values())
    points={v:obj.matrix_world@v.co for v in vertices}
    left=min((v for v in vertices if points[v].x<-.15),key=lambda v:points[v].z)
    right=min((v for v in vertices if points[v].x>.1),key=lambda v:points[v].z)
    ordered=[left]
    previous,current=left,adjacency[left][0]
    while current!=left:
        ordered.append(current)
        previous,current=current,next(v for v in adjacency[current] if v!=previous)
    split=ordered.index(right)
    chains=[ordered[:split+1],[left]+list(reversed(ordered[split:]))]
    rows=[]
    for chain in chains:
        parameters=[nearest_parameter(Vector((points[v].x,points[v].z))) for v in chain]
        parameters[0],parameters[-1]=0.0,lengths[-1]
        pools=[]
        epsilon=1e-7
        for index,parameter in enumerate(parameters):
            pools.append([parameter-epsilon*index,1])
            while len(pools)>1 and pools[-2][0]>pools[-1][0]:
                b=pools.pop()
                a=pools.pop()
                count=a[1]+b[1]
                pools.append([(a[0]*a[1]+b[0]*b[1])/count,count])
        parameters=[value for value,count in pools for _ in range(count)]
        row=[]
        for index,vertex in enumerate(chain):
            parameter=parameters[index]+epsilon*index
            projected=profile_point(parameter)
            point=points[vertex].copy()
            point.x,point.z=projected.x,projected.y
            vertex.co=obj.matrix_world.inverted()@point
            row.append((parameter,vertex))
        rows.append(row)
    a,b=rows
    i=j=0
    while i<len(a)-1 or j<len(b)-1:
        if i<len(a)-1 and (j==len(b)-1 or a[i+1][0]<b[j+1][0]):
            verts=(a[i][1],a[i+1][1],b[j][1])
            i+=1
        else:
            verts=(a[i][1],b[j+1][1],b[j][1])
            j+=1
        if len(set(verts))==3 and bm.faces.get(verts) is None:
            new_faces.append(bm.faces.new(verts))
new_faces += bmesh.ops.holes_fill(bm,edges=[e for e in bm.edges if e.is_boundary],sides=4)['faces']
layer = bm.loops.layers.uv.active
for face in new_faces:
    for loop in face.loops:
        point = obj.matrix_world @ loop.vert.co
        if point.z > -.228:
            outward = Vector(((point.x+.0315)/(.225**2), 0, (point.z+.228)/(.214**2))).normalized()
        else:
            outward = Vector((-1 if point.x < -.0315 else 1, 0, 0))
        sample = Vector((point.x, -.165, point.z)) + outward*.06
        nearest, normal, index, distance = tree.find_nearest(sample)
        a,b,c = triangles[index]
        uv = barycentric_transform(nearest, positions[a], positions[b], positions[c], *source_uv[index])
        loop[layer].uv = uv.xy
bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
isolated=[face for face in bm.faces if all(edge.is_boundary for edge in face.edges)]
if isolated:
    bmesh.ops.delete(bm,geom=isolated,context='FACES')
new_faces=[face for face in new_faces if face.is_valid]
boundary = sum(e.is_boundary for e in bm.edges)
print('BOUNDARY_REMAINDER', [(list((obj.matrix_world@v.co)[:]),len(v.link_faces)) for e in bm.edges if e.is_boundary for v in e.verts])
# 바닥과 만나는 작은 연결 구간은 별도 보정 전에 기록한다.
bm.to_mesh(mesh)
bm.free()
mesh.update()
bpy.ops.object.select_all(action='DESELECT')
obj.select_set(True)
bpy.context.view_layer.objects.active = obj
bpy.ops.export_scene.fbx(filepath=str(root/'Saved/GateFinishCandidate.fbx'), use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', add_leaf_bones=False, axis_forward='-Y', axis_up='Z')
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Saved/GateFinishCandidate.blend'))
report = {'addedTriangles':len(new_faces), 'remainingBoundaryEdges':boundary}
(root/'Saved/GateSeamFinish.json').write_text(json.dumps(report,indent=2))
print(json.dumps(report))
