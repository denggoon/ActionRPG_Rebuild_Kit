"""경비병 시험작의 어깨 판금 겹침과 관절 주변을 정리한다."""
import bpy
import bmesh
import math
from mathutils import Vector

collection=bpy.data.collections['Guard_Character']
rig=bpy.data.objects['Guard_Rig']
steel=bpy.data.materials['Guard_Silver']
edge=bpy.data.materials['Guard_Polished_Edge']
for obj in list(collection.objects):
    if obj.name.startswith(('Pauldron_Base','Pauldron_Layer','Pauldron_Trim','Shoulder_Stud')):
        bpy.data.objects.remove(obj,do_unlink=True)

def plate_object(name,vertices,faces,mat,bone_name,thickness=.007):
    data=bpy.data.meshes.new(name)
    data.from_pydata(vertices,[],faces)
    data.update()
    bm=bmesh.new();bm.from_mesh(data)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(data);bm.free()
    obj=bpy.data.objects.new(name,data);collection.objects.link(obj)
    data.materials.append(mat)
    for face in data.polygons:
        face.use_smooth=True
    if thickness:
        solid=obj.modifiers.new('Plate_Thickness','SOLIDIFY');solid.thickness=thickness
        bevel=obj.modifiers.new('Plate_Edge','BEVEL');bevel.width=.002;bevel.segments=2
    group=obj.vertex_groups.new(name=bone_name)
    group.add(list(range(len(vertices))),1,'REPLACE')
    arm=obj.modifiers.new('Guard_Armature','ARMATURE');arm.object=rig
    obj.parent=rig
    return obj

for side,label in [(-1,'R'),(1,'L')]:
    origin=Vector((side*.216,0,1.324))
    direction=Vector((side*.221,0,-.095)).normalized()
    up=Vector((side*.395,0,.919)).normalized()
    for index,(a,b,width,height) in enumerate([(-.055,.038,.111,.095),(.035,.097,.103,.080),(.093,.15,.089,.066)]):
        vertices=[]
        for row in range(4):
            t=row/3
            center=origin+direction*(a+(b-a)*t)
            taper=1-.1*t
            for i in range(17):
                theta=math.pi*i/16
                bump=.012*math.sin(math.pi*t)
                vertices.append(center+Vector((0,-1,0))*(width*taper*math.cos(theta))+up*((height+bump)*math.sin(theta)))
        faces=[(r*17+j,r*17+j+1,r*17+j+18,r*17+j+17) for r in range(3) for j in range(16)]
        if index == 0:
            # 목 쪽에서 어깨 판금의 빈 안쪽이 보이지 않도록 막는다.
            faces.append(tuple(range(16,-1,-1)))
        obj=plate_object('Shoulder_Plate_%d.%s'%(index,label),vertices,faces,steel,'upper_arm.'+label)
        trimverts=[]
        for i in range(17):
            p=vertices[51+i]
            for q in [p+up*.002,p+direction*.006+up*.002]:
                trimverts.append(q)
        plate_object('Shoulder_Edge_%d.%s'%(index,label),trimverts,[(i*2,i*2+1,i*2+3,i*2+2) for i in range(16)],edge,'upper_arm.'+label,.002)
    # 무릎 위 천이 끈 바깥으로 뾰족하게 드러나지 않게 안쪽 여유를 준다.
    obj=bpy.data.objects['Trouser_Thigh.'+label]
    for vertex in obj.data.vertices:
        if vertex.co.z<.58:
            factor=.88+max(0,vertex.co.z-.526)/.054*.12
            vertex.co.x=side*.106+(vertex.co.x-side*.106)*factor
            vertex.co.y=.008+(vertex.co.y-.008)*factor
    # 어깨 관절과 아래팔을 약하게 구부릴 수 있도록 천의 연결부에만 가중치를 분산한다.
    for name,start,end,proximal,distal in [
        ('Upper_Sleeve.'+label,origin,Vector((side*.437,0,1.229)),'spine','upper_arm.'+label),
        ('Elbow_Fabric.'+label,Vector((side*.437,0,1.229)),Vector((side*.627,-.006,1.141)),'upper_arm.'+label,'forearm.'+label)]:
        item=bpy.data.objects[name]
        first=item.vertex_groups.get(proximal) or item.vertex_groups.new(name=proximal)
        second=item.vertex_groups.get(distal) or item.vertex_groups.new(name=distal)
        axis=end-start
        for vertex in item.data.vertices:
            t=(vertex.co-start).dot(axis)/axis.length_squared
            weight=max(0,min(.42,(.20-t)*2.1))
            first.add([vertex.index],weight,'REPLACE')
            second.add([vertex.index],1-weight,'REPLACE')

for name in ['Guard_Silver','Guard_Polished_Edge']:
    mat=bpy.data.materials[name]
    shader=next(n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
    shader.inputs['Roughness'].default_value=.43 if name=='Guard_Silver' else .33
    shader.inputs['Metallic'].default_value=.52

bpy.context.scene.render.filepath='D:/Portfolio/UnrealProjects/MMO/SourceArt/Characters/NPC/Models/VillageGuard/guard_preview.png'
bpy.ops.wm.save_as_mainfile(filepath='D:/Portfolio/UnrealProjects/MMO/SourceArt/Characters/NPC/Models/VillageGuard/VillageGuard_Prototype_v1.blend')
bpy.ops.render.render(write_still=True)
print('어깨 판금과 관절 주변 정리 완료')
