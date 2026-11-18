"""리깅 전후의 정점·면을 비교해 치마 길이와 원본 외형 보존을 확인한다."""
import bpy,numpy as np,json
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO');report={'passed':True,'roles':{}}
def positions(mesh):
    points=np.empty(len(mesh.data.vertices)*3);mesh.data.vertices.foreach_get('co',points)
    matrix=np.array(mesh.matrix_world)
    return points.reshape(-1,3)@matrix[:3,:3].T+matrix[:3,3]
for role in ['Blacksmith','Guard','Market','Innkeeper','Child']:
    bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
    bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation'/f'{role}.glb'))
    source=next(o for o in bpy.context.scene.objects if o.type=='MESH');points=positions(source);faces=len(source.data.polygons)
    bpy.ops.wm.open_mainfile(filepath=str(root/'Import/NPCAnimation'/f'{role}-rigged.blend'))
    target=next(o for o in bpy.context.scene.objects if o.type=='MESH');current=positions(target)
    same=points.shape==current.shape and len(target.data.polygons)==faces
    difference=float(np.max(np.linalg.norm(points-current,axis=1))) if same else None
    passed=same and difference<.00001
    report['roles'][role]={'passed':passed,'vertices':len(points),'faces':faces,'maximum_vertex_difference_m':difference}
    report['passed'] &= passed
(root/'Docs/Characters/NPCAnimation/source-geometry.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('RESIDENT_SOURCE_GEOMETRY_RESULT',report['passed'])
