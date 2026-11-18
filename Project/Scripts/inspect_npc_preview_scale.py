import bpy,json
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.wm.open_mainfile(filepath=str(root/'Import/NPCAnimation/idle-preview.blend'))
report=[]
for o in bpy.context.scene.objects:
    if o.type in ['MESH','ARMATURE']:
        row={'name':o.name,'scale':list(o.scale),'location':list(o.location),'dimensions':list(o.dimensions)}
        if o.type=='MESH':
            ev=o.evaluated_get(bpy.context.evaluated_depsgraph_get()); points=[ev.matrix_world@v.co for v in ev.data.vertices]
            row['evaluated_bounds']=[[min(v[k] for v in points),max(v[k] for v in points)] for k in range(3)]
        report.append(row)
(root/'Docs/Characters/NPCAnimation/preview-scale.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
