"""성문 안쪽을 닫힌 돌 블록과 아치로 다시 구성한다."""
import bpy, bmesh, math, json
from pathlib import Path
from mathutils import Vector

root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.wm.open_mainfile(filepath=str(root/'SourceArt/Environment/Gates/GateSeparatedUnfinished.blend'))
frame=bpy.data.objects['SM_GateFrame']
# 원본 색상 지도에서 창문과 나무가 섞이지 않은 돌 표면을 사용한다.
patches=[Vector((910/1400,1-810/1400))]

material=frame.data.materials[0]
uv_name=frame.data.uv_layers.active.name
pieces=[]

def piece(name, vertices, faces, mortar=False):
    data=bpy.data.meshes.new(name)
    data.from_pydata(vertices,[],faces)
    data.materials.append(material)
    data.uv_layers.new(name=uv_name)
    patch=patches[len(pieces)%len(patches)]
    for polygon in data.polygons:
        for k,loop in enumerate(polygon.loop_indices):
            coordinates=[(0,0),(1,0),(1,1),(0,1)]
            u,v=coordinates[k%4]
            if mortar:
                data.uv_layers.active.data[loop].uv=patch
            else:
                data.uv_layers.active.data[loop].uv=patch+Vector(((u-.5)*.007,(v-.5)*.007))
    obj=bpy.data.objects.new(name,data)
    bpy.context.collection.objects.link(obj)
    if not mortar:
        modifier=obj.modifiers.new('StoneEdge','BEVEL')
        modifier.width=.0003
        modifier.segments=1
        bpy.context.view_layer.objects.active=obj
        bpy.ops.object.modifier_apply(modifier=modifier.name)
    bm=bmesh.new()
    bm.from_mesh(data)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    assert not any(e.is_boundary for e in bm.edges), name
    bm.to_mesh(data)
    bm.free()
    pieces.append(obj)

def prism(name, contour, front, back, mortar=False):
    vertices=[(p.x,y,p.y) for y in [front,back] for p in contour]
    count=len(contour)
    faces=[tuple(range(count-1,-1,-1)),tuple(range(count,2*count))]
    faces += [(i,(i+1)%count,(i+1)%count+count,i+count) for i in range(count)]
    piece(name,vertices,faces,mortar)

left,right=-.238,.178
center=(left+right)*.5
spring,bottom=-.228,-.511
radius=(right-left)*.5
height=.195
front,back=-.145,.160
outer=.052
gap=.0002
segments=12
inner=[Vector((left,bottom)),Vector((left,spring))]
inner += [Vector((center+radius*math.cos(math.pi*(1-i/segments)),spring+height*math.sin(math.pi*(1-i/segments)))) for i in range(1,segments+1)]
inner.append(Vector((right,bottom)))
outside=[Vector((left-outer,bottom)),Vector((left-outer,spring))]
outside += [Vector((center+(radius+outer)*math.cos(math.pi*(1-i/segments)),spring+(height+outer)*math.sin(math.pi*(1-i/segments)))) for i in range(1,segments+1)]
outside.append(Vector((right+outer,bottom)))

# 내부의 닫힌 바탕이 블록 줄눈 뒤로 배경이 비치는 것을 막는다.
for i in range(len(inner)-1):
    def inset(point):
        if point.y<=spring:
            return Vector((point.x+(-.00005 if point.x<center else .00005),point.y))
        return Vector((center+(point.x-center)*(1+.00005/radius),spring+(point.y-spring)*(1+.00005/height)))
    contour=[inset(inner[i]),inset(inner[i+1]),outside[i+1],outside[i]]
    prism(f'Backing_{i}',contour,front+.0005,back-.0005,True)

for side in [-1,1]:
    x=left if side==-1 else right
    for row in range(5):
        low=bottom+(spring-bottom)*row/5+gap*.5
        high=bottom+(spring-bottom)*(row+1)/5-gap*.5
        for column in range(3):
            y0=front+(back-front)*column/3+gap*.5
            y1=front+(back-front)*(column+1)/3-gap*.5
            contour=[Vector((x,low)),Vector((x,high)),Vector((x+side*outer,high)),Vector((x+side*outer,low))]
            prism(f'Jamb_{side}_{row}_{column}',contour,y0,y1)

for arc in range(segments):
    theta0=math.pi*(1-arc/segments)-.002
    theta1=math.pi*(1-(arc+1)/segments)+.002
    def arc_point(theta, thickness):
        return Vector((center+(radius+thickness)*math.cos(theta),spring+(height+thickness)*math.sin(theta)))
    contour=[arc_point(theta0,0),arc_point(theta1,0),arc_point(theta1,outer),arc_point(theta0,outer)]
    for column in range(3):
        y0=front+(back-front)*column/3+gap*.5
        y1=front+(back-front)*(column+1)/3-gap*.5
        prism(f'Vault_{arc}_{column}',contour,y0,y1)

bpy.ops.object.select_all(action='DESELECT')
frame.select_set(True)
for obj in pieces:
    obj.select_set(True)
bpy.context.view_layer.objects.active=frame
bpy.ops.object.join()
frame.name='SM_GateFrame'
bpy.ops.export_scene.fbx(filepath=str(root/'Saved/GateFinishCandidate.fbx'),use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',add_leaf_bones=False,axis_forward='-Y',axis_up='Z')
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Saved/GateFinishCandidate.blend'))
report={'closedLiningPieces':len(pieces),'archSegments':segments,'doorwayWidthCm':(right-left)*100*10.25,'depthCm':(back-front)*100*8,'addedTriangles':sum(len(p.vertices)-2 for p in frame.data.polygons)-28164}
(root/'Saved/GateSeamFinish.json').write_text(json.dumps(report,indent=2))
print(json.dumps(report))
