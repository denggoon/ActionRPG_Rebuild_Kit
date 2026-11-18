"""앉기 자세에서 위팔 정점의 혼합 회전 수축과 영향을 주는 뼈를 기록한다."""
import bpy,json,numpy as np
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation/Child_Sitting.glb'))
mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH');rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
bpy.context.scene.frame_set(20)
rows=[]
for vertex in mesh.data.vertices:
    weights={mesh.vertex_groups[g.group].name:g.weight for g in vertex.groups}
    arm=max(weights.get('LeftArm',0),weights.get('RightArm',0))
    if arm<.2:continue
    matrix=sum((g.weight*np.array((rig.pose.bones[mesh.vertex_groups[g.group].name].matrix@rig.data.bones[mesh.vertex_groups[g.group].name].matrix_local.inverted()).to_3x3()) for g in vertex.groups),np.zeros((3,3)))
    ratios=np.linalg.svd(matrix,compute_uv=False)
    rows.append({'vertex':vertex.index,'position':list(vertex.co),'minimum_axis':float(ratios[-1]),'area':float(ratios[-1]*ratios[-2]),'weights':weights})
rows.sort(key=lambda row:row['minimum_axis'])
report={'vertices':len(rows),'worst':rows[:15],'axis_percentiles':np.percentile([row['minimum_axis'] for row in rows],[0,5,25,50,95]).tolist()}
(root/'Docs/Characters/NPCAnimation/child-upper-arm-diagnosis.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('UPPER_ARM_DIAGNOSIS',report)
