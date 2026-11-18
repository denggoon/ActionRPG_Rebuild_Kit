"""앉기 전 구간의 팔뚝 중심부에서 가중치 혼합에 의한 두께 수축을 검사한다."""
import bpy,numpy as np,json
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation/Child_Sitting.glb'))
mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH');rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
groups=[g.name for g in mesh.vertex_groups]
selected=[]
upper=[]
for vertex in mesh.data.vertices:
    weights={mesh.vertex_groups[g.group].name:g.weight for g in vertex.groups}
    if max(weights.get('LeftArm',0),weights.get('RightArm',0))>=.2:
        upper.append(vertex)
    for side in ['Left','Right']:
        if weights.get(side+'ForeArm',0)<.8:continue
        a=rig.data.bones[side+'ForeArm'].head_local;b=rig.data.bones[side+'Hand'].head_local
        t=(vertex.co-a).dot(b-a)/(b-a).length_squared
        if .2<t<.8:selected.append(vertex)
weights=np.zeros((len(selected),len(groups)))
upper_weights=np.zeros((len(upper),len(groups)))
for row,vertex in enumerate(upper):
    for g in vertex.groups:upper_weights[row,g.group]=g.weight
for row,vertex in enumerate(selected):
    for g in vertex.groups:weights[row,g.group]=g.weight
minimum=1.0;minimum_area=1.0;samples=0
upper_minimum=1.0;upper_area=1.0
start,end=rig.animation_data.action.frame_range
for frame in range(int(start),int(end)+1):
    bpy.context.scene.frame_set(frame)
    matrices=np.array([np.array((rig.pose.bones[name].matrix@rig.data.bones[name].matrix_local.inverted()).to_3x3()) for name in groups])
    mixed=np.einsum('vb,bij->vij',weights,matrices)
    singular=np.linalg.svd(mixed,compute_uv=False)
    minimum=min(minimum,float(np.min(singular)))
    minimum_area=min(minimum_area,float(np.min(singular[:,1]*singular[:,2])));samples+=1
    upper_singular=np.linalg.svd(np.einsum('vb,bij->vij',upper_weights,matrices),compute_uv=False)
    upper_minimum=min(upper_minimum,float(np.min(upper_singular)))
    upper_area=min(upper_area,float(np.min(upper_singular[:,1]*upper_singular[:,2])))
report={'passed':minimum>.75 and minimum_area>.65,'frames':samples,'forearm_vertices':len(selected),'minimum_axis_ratio':minimum,'minimum_cross_section_ratio':minimum_area,'scope':'팔뚝 중심부의 선형 스키닝 혼합 수축'}
report.update({'upper_arm_vertices':len(upper),'upper_arm_minimum_axis_ratio':upper_minimum,'upper_arm_minimum_cross_section_ratio':upper_area,'scope':'팔뚝 중심부와 위팔 영향 정점의 선형 스키닝 혼합 수축'})
report['passed'] &= upper_minimum>.85 and upper_area>.75
(root/'Docs/Characters/NPCAnimation/child-arm-volume.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('CHILD_ARM_VOLUME_RESULT',report)
