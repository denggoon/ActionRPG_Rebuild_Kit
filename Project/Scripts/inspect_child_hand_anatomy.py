import bpy,numpy as np,json
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.wm.open_mainfile(filepath=str(root/'Import/NPCAnimation/Child-rigged.blend'))
m=next(o for o in bpy.context.scene.objects if o.type=='MESH');a=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
r={}
for side in ['Left','Right']:
 group=m.vertex_groups[side+'Hand'].index
 points=np.array([list(v.co) for v in m.data.vertices if any(g.group==group and g.weight>.55 for g in v.groups)])
 mean=points.mean(axis=0);eigen,axes=np.linalg.eigh(np.cov((points-mean).T))
 r[side]={'mean':mean.tolist(),'bounds':[points.min(axis=0).tolist(),points.max(axis=0).tolist()],'eigen':eigen.tolist(),'axes':axes.tolist(),'hand':list(a.data.bones[side+'Hand'].head_local),'elbow':list(a.data.bones[side+'ForeArm'].head_local)}
(root/'Docs/Characters/NPCAnimation/child-hand-anatomy.json').write_text(json.dumps(r,indent=2),encoding='utf-8')
