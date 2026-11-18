"""겉옷과 장갑의 연결 성분을 조사해 가중치 영역을 분리한다."""
import bpy,json
from pathlib import Path
from collections import defaultdict
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.wm.open_mainfile(filepath=str(root/'Import/With/With_4_3.blend'))
mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH')
parent=list(range(len(mesh.data.vertices)))
def find(i):
    while parent[i]!=i:
        parent[i]=parent[parent[i]];i=parent[i]
    return i
def union(a,b):
    a=find(a);b=find(b)
    if a!=b:parent[b]=a
for edge in mesh.data.edges:union(*edge.vertices)
weld={}
for v in mesh.data.vertices:
    key=tuple(round(float(x),3) for x in v.co)
    if key in weld:union(v.index,weld[key])
    else:weld[key]=v.index
groups=defaultdict(list)
for v in mesh.data.vertices:groups[find(v.index)].append(v)
rows=[]
for vs in sorted(groups.values(),key=len,reverse=True)[:35]:
    rows.append({'count':len(vs),'min':[min(v.co[i] for v in vs)/172 for i in range(3)],'max':[max(v.co[i] for v in vs)/172 for i in range(3)]})
(root/'Saved/WithIslands.json').write_text(json.dumps(rows,indent=2),encoding='utf-8')
