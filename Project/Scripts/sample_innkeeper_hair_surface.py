"""표시한 가닥과 얼굴의 깊이를 비교해 수정 범위를 제한한다."""
import bpy,json
from pathlib import Path
from mathutils import Vector
from mathutils.bvhtree import BVHTree
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.wm.open_mainfile(filepath=str(root/'Import/NPCAnimation/Innkeeper-rigged.blend'))
mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH')
points=[mesh.matrix_world@v.co for v in mesh.data.vertices]
bvh=BVHTree.FromPolygons(points,[list(p.vertices) for p in mesh.data.polygons])
h=max(p.z for p in points);center=Vector((0,0,h*.88));location=center+Vector((h*.1,-h*2,h*.04))
rotation=(center-location).to_track_quat('-Z','Y');right=rotation@Vector((1,0,0));up=rotation@Vector((0,1,0));direction=rotation@Vector((0,0,-1))
rows=[]
for x,y in [(415,260),(420,300),(411,330),(401,365),(405,395),(393,300),(443,300),(270,310),(280,330),(635,310),(630,325),(620,380),(290,385),(370,250),(385,275),(410,270),(420,280)]:
    origin=location+right*((x/900-.5)*h*.35)+up*((.5-y/900)*h*.35)
    point,normal,index,distance=bvh.ray_cast(origin,direction)
    if point is not None:
        rows.append({'pixel':[x,y],'point':list(point),'normal':list(normal),'face':index})
(root/'Saved/InnkeeperHairReview/samples.json').write_text(json.dumps(rows,indent=2),encoding='utf-8')
print(json.dumps(rows))
