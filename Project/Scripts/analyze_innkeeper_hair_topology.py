"""머리카락 조각의 연결 관계와 텍스처 좌표를 조사한다."""
import bpy,json
import numpy as np
from pathlib import Path
from bpy_extras.object_utils import world_to_camera_view
from mathutils import Vector
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.wm.open_mainfile(filepath=str(root/'Import/NPCAnimation/Innkeeper-rigged.blend'))
mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH')
points=np.array([list(mesh.matrix_world@v.co) for v in mesh.data.vertices])
keys=[tuple(round(float(x),6) for x in p) for p in points]
unique={};indices=[]
for key in keys:
    indices.append(unique.setdefault(key,len(unique)))
parent=list(range(len(unique)))
def find(i):
    while parent[i]!=i:
        parent[i]=parent[parent[i]];i=parent[i]
    return i
for edge in mesh.data.edges:
    a,b=(find(indices[i]) for i in edge.vertices)
    parent[a]=b
groups={}
for index,key in enumerate(indices):
    groups.setdefault(find(key),[]).append(index)
rows=[]
for group in groups.values():
    p=points[group]
    if p[:,2].max()>1.56:
        rows.append({'count':len(group),'min':p.min(axis=0).tolist(),'max':p.max(axis=0).tolist(),'indices':group[:5]})
rows.sort(key=lambda r:-r['count'])
materials=[]
for m in mesh.data.materials:
    materials.append({'name':m.name,'images':[{'name':n.image.name,'size':list(n.image.size),'path':n.image.filepath} for n in m.node_tree.nodes if n.type=='TEX_IMAGE' and n.image]})
(root/'Saved/InnkeeperHairReview/topology.json').write_text(json.dumps({'groups':rows,'materials':materials},indent=2),encoding='utf-8')
print('HAIR_GROUPS',len(rows))
