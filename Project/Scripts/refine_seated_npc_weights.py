"""피부와 옷의 색·관절 거리를 구분해 앉을 때 천이 팔다리를 끌지 않게 한다."""
import bpy,json
import numpy as np
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.wm.open_mainfile(filepath=str(root/'Import/NPCAnimation/Child-rigged.blend'))
mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH'); arm=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
images=[node.image for mat in mesh.data.materials for node in mat.node_tree.nodes if node.type=='TEX_IMAGE' and node.image]
print('CHILD_IMAGES',[(image.name,list(image.size)) for image in images])
texture=next(image for image in images if image.size[0]>1000)
w,h=texture.size;pixels=np.array(texture.pixels[:],dtype=np.float32).reshape(h,w,4)
uv=mesh.data.uv_layers.active.data
colors=np.zeros((len(mesh.data.vertices),3)); counts=np.zeros(len(colors))
for loop in mesh.data.loops:
    u,v=uv[loop.index].uv
    colors[loop.vertex_index]+=pixels[min(h-1,int((v%1)*h)),min(w-1,int((u%1)*w)),:3];counts[loop.vertex_index]+=1
colors/=np.maximum(counts[:,None],1)
names=['Hips','Spine','Spine1','Spine2','Neck','Head']+[side+part for side in ['Left','Right'] for part in ['Arm','ForeArm','Hand','UpLeg','Leg','Foot','ToeBase']]
bones=[arm.data.bones[name] for name in names]
skirt_count=0
for vertex in mesh.data.vertices:
    position=vertex.co;side='Left' if position.x>=0 else 'Right';r,g,b=colors[vertex.index]
    arm_distance=10
    for part in ['Arm','ForeArm','Hand']:
        bone=arm.data.bones[side+part];a=bone.head_local;delta=bone.tail_local-a
        factor=max(0,min(1,(position-a).dot(delta)/max(delta.length_squared,1e-8)))
        arm_distance=min(arm_distance,(position-a-delta*factor).length)
    arm_region=abs(position.x)>.27 and arm_distance<.115
    skin=bool(r>.45 and b>.32 and .72<b/max(g,.001)<.98 and 1.02<r/max(g,.001)<1.42)
    if position.z>1.45:
        weights=[('Head',1)]
    else:
        arm_factor=max(0,min(1,(.18-arm_distance)/.10))*max(0,min(1,(abs(position.x)-.14)/.09))
        values=[]
        for bone in bones:
            a=bone.head_local;delta=bone.tail_local-a;t=max(0,min(1,(position-a).dot(delta)/max(delta.length_squared,1e-8)))
            is_arm=any(part in bone.name for part in ['Arm','Hand'])
            coefficient=arm_factor if is_arm else 1-arm_factor
            values.append((max(.0001,coefficient)/max((position-a-delta*t).length,.008)**4,bone.name))
        values.sort(reverse=True);weights=[(key,value) for value,key in values[:4]]
    for assignment in list(vertex.groups): mesh.vertex_groups[assignment.group].remove([vertex.index])
    total=sum(value for _,value in weights)
    for name,value in weights: mesh.vertex_groups[name].add([vertex.index],value/total,'REPLACE')
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Import/NPCAnimation/Child-rigged.blend'))
(root/'Docs/Characters/NPCAnimation/child-cloth.json').write_text(json.dumps({'skirt_vertices':skirt_count,'texture':texture.name}),encoding='utf-8')
print('CHILD_SEATED_WEIGHTS_OK',skirt_count)
