"""앉은 어린이의 치마를 무릎 위로 덮이는 형태로 보정한다."""
import bpy,math,json
import numpy as np
from pathlib import Path
from mathutils import Vector
from mathutils.kdtree import KDTree
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation/Child_Sitting.glb'))
arm=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE');mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH')
bpy.context.scene.frame_set(30)
evaluated=mesh.evaluated_get(bpy.context.evaluated_depsgraph_get())
tree=KDTree(len(mesh.data.vertices));posed=[]
for v in mesh.data.vertices:
    tree.insert(mesh.matrix_world@v.co,v.index)
    posed.append(evaluated.matrix_world@evaluated.data.vertices[v.index].co)
tree.balance()
hip=arm.matrix_world@arm.pose.bones['Hips'].head
deform=arm.matrix_world@arm.pose.bones['Hips'].matrix@arm.data.bones['Hips'].matrix_local.inverted()@arm.matrix_world.inverted()
inverse=deform.inverted()
bpy.ops.wm.open_mainfile(filepath=str(root/'Import/NPCAnimation/Child-rigged.blend'))
mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH');arm=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
texture=next(n.image for mat in mesh.data.materials for n in mat.node_tree.nodes if n.type=='TEX_IMAGE' and n.image and 'BaseColor' in n.image.name)
w,h=texture.size;pixels=np.array(texture.pixels[:],dtype=np.float32).reshape(h,w,4)
colors=np.zeros((len(mesh.data.vertices),3));counts=np.zeros(len(colors));uv=mesh.data.uv_layers.active.data
for loop in mesh.data.loops:
    u,v=uv[loop.index].uv;colors[loop.vertex_index]+=pixels[min(h-1,int((v%1)*h)),min(w-1,int((u%1)*w)),:3];counts[loop.vertex_index]+=1
colors/=np.maximum(counts[:,None],1)
def arm_region(p):
    if abs(p.x)<.27:return False
    side='Left' if p.x>=0 else 'Right'
    for part in ['Arm','ForeArm','Hand']:
        bone=arm.data.bones[side+part];a=bone.head_local;delta=bone.tail_local-a
        factor=max(0,min(1,(p-a).dot(delta)/max(delta.length_squared,1e-8)))
        if (p-a-delta*factor).length<.115:return True
    return False
seeds=[]
for vertex in mesh.data.vertices:
    p=vertex.co;r,g,b=colors[vertex.index]
    skin=bool(r>.45 and b>.32 and .72<b/max(g,.001)<.98 and 1.02<r/max(g,.001)<1.42)
    if not skin and not arm_region(p) and .51<p.z<1.035 and abs(p.x)<.46:seeds.append(p.copy())
cloth_tree=KDTree(len(seeds))
for index,p in enumerate(seeds):cloth_tree.insert(p,index)
cloth_tree.balance()
changed=0;maximum_match_error=0
for vertex in mesh.data.vertices:
    p=vertex.co.copy();r,g,b=colors[vertex.index]
    skin=bool(r>.45 and b>.32 and .72<b/max(g,.001)<.98 and 1.02<r/max(g,.001)<1.42)
    # 같은 천의 밝고 어두운 무늬가 서로 다른 변형을 받지 않도록 이웃 표면을 포함한다.
    if arm_region(p) or not (.49<p.z<1.035 and abs(p.x)<.47):continue
    if cloth_tree.find(p)[2]>.045:continue
    radius=max(math.hypot(p.x,p.y),.001);front=(1-p.y/radius)*.5
    front_shape=front*(2-front)
    t=max(0,min(1,(1.035-p.z)/.48));side=(p.x/radius)**2
    curtain=max(0,min(1,(t-.65)/.35));curtain=curtain*curtain*(3-2*curtain)
    desired=Vector((hip.x+p.x*(1-.10*t),hip.y+p.y*(1-t)+(.12-.82*front_shape)*t,hip.z+.11+.07*math.sin(math.pi*t)-(.10+.10*side-.03*(1-front))*t-.38*curtain*front-.10*t*(1-front)))
    _,index,error=tree.find(p);maximum_match_error=max(maximum_match_error,error)
    amount=max(0,min(1,t/.25));amount=amount*amount*(3-2*amount)
    desired=posed[index].lerp(desired,amount)
    vertex.co=inverse@desired
    for assignment in list(vertex.groups):mesh.vertex_groups[assignment.group].remove([vertex.index])
    mesh.vertex_groups['Hips'].add([vertex.index],1,'REPLACE');changed+=1
assert maximum_match_error<.0001,maximum_match_error
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Import/NPCAnimation/Child-seated-cloth.blend'))
report={'cloth_vertices':changed,'maximum_source_match_error_m':maximum_match_error,'posed_hip':list(hip),'hem_front_cm':70,'hem_drop_cm':37}
(root/'Docs/Characters/NPCAnimation/seated-cloth-shape.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('SEATED_CLOTH_SHAPE_OK',report)
