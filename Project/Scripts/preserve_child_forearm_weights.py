"""팔뚝 중심의 불필요한 다른 관절 혼합을 줄여 원래 두께를 유지한다."""
import bpy,json
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.wm.open_mainfile(filepath=str(root/'Import/NPCAnimation/Child-rigged.blend'))
mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH');rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
def smooth(t):
    t=max(0,min(1,t));return t*t*(3-2*t)
changed=0
for vertex in mesh.data.vertices:
    weights={mesh.vertex_groups[g.group].name:g.weight for g in vertex.groups}
    for side in ['Left','Right']:
        name=side+'ForeArm'
        if weights.get(name,0)<.6:continue
        a=rig.data.bones[name].head_local;b=rig.data.bones[side+'Hand'].head_local;delta=b-a
        t=(vertex.co-a).dot(delta)/delta.length_squared
        amount=smooth((t-.05)/.15)*smooth((.95-t)/.15)
        if amount<.00001:continue
        weights={key:value*(1-amount) for key,value in weights.items()};weights[name]=weights.get(name,0)+amount
        for assignment in list(vertex.groups):mesh.vertex_groups[assignment.group].remove([vertex.index])
        for key,value in weights.items():
            if value>.000001:mesh.vertex_groups[key].add([vertex.index],value,'REPLACE')
        changed+=1;break
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Import/NPCAnimation/Child-rigged.blend'))
(root/'Docs/Characters/NPCAnimation/child-forearm-weights.json').write_text(json.dumps({'changed_vertices':changed,'geometry_changed':False}),encoding='utf-8')
exec((root/'Scripts/export_seated_npc.py').read_text(encoding='utf-8'))
