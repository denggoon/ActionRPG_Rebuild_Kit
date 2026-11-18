"""손가락 뼈가 없는 주민 손 메시에서 손가락 방향과 손등 평면을 측정한다."""
import bpy,numpy as np,json
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO');report={}
for role in ['Blacksmith','Guard','Market','Innkeeper']:
    bpy.ops.wm.open_mainfile(filepath=str(root/'Import/NPCAnimation'/(role+'-rigged.blend')))
    mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH');rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE');report[role]={}
    for side in ['Left','Right']:
        group=mesh.vertex_groups[side+'Hand'].index
        points=np.array([list(v.co) for v in mesh.data.vertices if any(g.group==group and g.weight>.1 for g in v.groups) and abs(v.co.x)>abs(rig.data.bones[side+'Hand'].head_local.x)])
        center=points.mean(axis=0);values,axes=np.linalg.eigh(np.cov((points-center).T))
        normal=axes[:,0];fingers=max([axes[:,1],axes[:,2]],key=lambda axis:abs(axis[0]));head=np.array(rig.data.bones[side+'Hand'].head_local)
        if fingers[0]*(1 if side=='Left' else -1)<0:fingers=-fingers
        if normal[2]<0:normal=-normal
        # Blender의 앞쪽 -Y를 언리얼의 +Y로 바꾼다.
        report[role][side]={'fingers_ue':(fingers*np.array([1,-1,1])).tolist(),'dorsal_ue':(normal*np.array([1,-1,1])).tolist(),'vertices':len(points)}
(root/'Docs/Characters/NPCAnimation/hand-anatomy-axes.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('HAND_ANATOMY_AXES',report)


