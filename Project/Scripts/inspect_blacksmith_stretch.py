import bpy,json
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation/Blacksmith_MaleIdle.glb'))
bpy.context.scene.frame_set(30)
m=next(o for o in bpy.context.scene.objects if o.type=='MESH')
e=m.evaluated_get(bpy.context.evaluated_depsgraph_get())
rows=[]
for edge in m.data.edges:
 a,b=edge.vertices
 rest=(m.data.vertices[a].co-m.data.vertices[b].co).length
 stretch=(e.data.vertices[a].co-e.data.vertices[b].co).length
 if stretch>rest*5 and stretch>.10:
  for i in [a,b]:
   v=m.data.vertices[i];rows.append({'index':i,'rest':list(v.co),'pose':list(e.data.vertices[i].co),'weights':[(m.vertex_groups[g.group].name,g.weight) for g in v.groups],'edge_rest':rest,'edge_pose':stretch})
rows.sort(key=lambda r:-r['edge_pose'])
(root/'Docs/Characters/NPCAnimation/blacksmith-stretch.json').write_text(json.dumps(rows[:70],indent=2),encoding='utf-8')
print('STRETCHED_EDGES',len(rows))
