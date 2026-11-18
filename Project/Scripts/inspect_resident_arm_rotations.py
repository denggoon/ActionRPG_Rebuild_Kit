"""위팔과 몸통의 상대 회전 및 정점 수축을 대기 자세에서 측정한다."""
import bpy,json,numpy as np,math
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO');report={}
for role,clip in [('Innkeeper','MaleIdle'),('Child','Sitting')]:
    bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
    bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation'/f'{role}_{clip}.glb'))
    mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH');rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
    bpy.context.scene.frame_set(20)
    bones={name:round(math.degrees((rig.pose.bones[name].matrix@rig.data.bones[name].matrix_local.inverted()).to_quaternion().angle),2) for name in ['LeftShoulder','LeftArm','LeftForeArm','LeftHand','Spine2']}
    values=[]
    for v in mesh.data.vertices:
        weights={mesh.vertex_groups[g.group].name:g.weight for g in v.groups}
        if max(weights.get('LeftArm',0),weights.get('RightArm',0))<.2:continue
        mat=sum((g.weight*np.array((rig.pose.bones[mesh.vertex_groups[g.group].name].matrix@rig.data.bones[mesh.vertex_groups[g.group].name].matrix_local.inverted()).to_3x3()) for g in v.groups),np.zeros((3,3)))
        s=np.linalg.svd(mat,compute_uv=False);values.append(float(s[-1]))
    report[role]={'rotation_degrees':bones,'axis_percentiles':np.percentile(values,[0,5,25,50,95]).tolist()}
(root/'Docs/Characters/NPCAnimation/arm-rotation-diagnosis.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('ARM_ROTATIONS',report)
