"""원본의 부위별 경계와 관절 후보를 기록한다."""
import bpy, json
import numpy as np
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath='D:/Portfolio/UnrealProjects/MMO_Unreal/Resources/Models/chr_With/SM_Character_4_3.fbx',use_anim=False)
mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH')
bpy.context.view_layer.objects.active=mesh
mesh.select_set(True)
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
co=np.array([v.co[:] for v in mesh.data.vertices]); low=co.min(0); high=co.max(0)
co=(co-low[2]*np.array([0,0,1]))/(high[2]-low[2])
rows={}
for i,slot in enumerate(mesh.material_slots):
    ids=sorted({v for p in mesh.data.polygons if p.material_index==i for v in p.vertices})
    rows[slot.material.name]={'min':co[ids].min(0).tolist(),'max':co[ids].max(0).tolist(),'vertices':len(ids)}
rows['sections']=[{'z':round(float(z),2),'x_percentiles':np.percentile(co[(abs(co[:,2]-z)<.015)&(co[:,0]>0),0],[0,25,50,75,100]).tolist()} for z in np.arange(.1,.86,.05)]
(root/'Saved/WithGeometryAudit.json').write_text(json.dumps(rows,indent=2),encoding='utf-8')
