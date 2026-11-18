import bpy,json
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.wm.open_mainfile(filepath=str(root/'Import/NPCAnimation/Innkeeper-rigged.blend'))
m=next(o for o in bpy.context.scene.objects if o.type=='MESH')
head=[p for p in m.data.polygons if p.center.z>1.6]
for layer in m.data.uv_layers:
 points=[];faces=[]
 for p in head:
  ids=[]
  for i in p.loop_indices:
   u=layer.data[i].uv;ids.append(len(points));points.append(Vector((u.x,u.y,0)))
  faces.append(ids)
 tree=BVHTree.FromPolygons(points,faces)
 overlaps=[]
 for p in head[::7]:
  if not (-.07<p.center.x<.01 and 1.75<p.center.z<1.84 and p.center.y<-.06):continue
  u=sum((layer.data[i].uv for i in p.loop_indices),Vector((0,0)))/len(p.loop_indices)
  hits=tree.find_nearest_range(Vector((u.x,u.y,0)),1e-7)
  if len(hits)>1:
   overlaps.append({'face':p.index,'point':list(p.center),'others':[{'face':head[h[2]].index,'point':list(head[h[2]].center)} for h in hits]})
 print('UV_OVERLAP',layer.name,len(overlaps))
 (root/'Saved/InnkeeperHairReview'/('overlap-'+layer.name+'.json')).write_text(json.dumps(overlaps[:20],indent=2))
