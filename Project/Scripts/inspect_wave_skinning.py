"""손 인사에서 팔 구간의 상대 회전과 혼합 수축을 확인한다."""
import bpy,numpy as np,json,math
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO');report={}
for role in ['Market','Innkeeper','Guard','Blacksmith']:
    bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
    bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation'/(role+'_Waving.glb')))
    rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE');mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH')
    bpy.context.scene.frame_set(5)
    matrices={b.name:rig.pose.bones[b.name].matrix@b.matrix_local.inverted() for b in rig.data.bones}
    rows=[]
    for v in mesh.data.vertices:
        weights={mesh.vertex_groups[g.group].name:g.weight for g in v.groups}
        if weights.get('RightForeArm',0)<.2:continue
        mixed=sum((g.weight*np.array(matrices[mesh.vertex_groups[g.group].name].to_3x3()) for g in v.groups),np.zeros((3,3)))
        rows.append(float(np.linalg.svd(mixed,compute_uv=False)[-1]))
    report[role]={'axis_percentiles':np.percentile(rows,[0,5,50]).tolist(),'upper_forearm_delta_angle':math.degrees(matrices['RightArm'].to_quaternion().rotation_difference(matrices['RightForeArm'].to_quaternion()).angle),'forearm_hand_delta_angle':math.degrees(matrices['RightForeArm'].to_quaternion().rotation_difference(matrices['RightHand'].to_quaternion()).angle)}
(root/'Saved/NpcWaveReview/skinning.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('WAVE_SKINNING',report)
