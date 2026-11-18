"""실제 어깨 안쪽에 팔 관절을 맞추고 소매가 쇄골에 붙어 남지 않게 가중치를 고친다."""
import bpy,json
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO')
report={}
for role,ratio in [('Blacksmith',.12),('Guard',.11),('Market',.10),('Innkeeper',.12)]:
    bpy.ops.wm.open_mainfile(filepath=str(root/'Import/NPCAnimation'/f'{role}-rigged.blend'))
    mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH')
    arm=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
    height=max(v.co.z for v in mesh.data.vertices)
    bpy.context.view_layer.objects.active=arm;bpy.ops.object.mode_set(mode='EDIT')
    for side,sign in [('Left',1),('Right',-1)]:
        bone=arm.data.edit_bones[side+'Arm'];bone.head.x=sign*height*ratio
        arm.data.edit_bones[side+'Shoulder'].tail=bone.head
    bpy.ops.object.mode_set(mode='OBJECT')
    bones=[b for b in arm.data.bones if not b.name.endswith(('End','_End','Shoulder'))]
    for vertex in mesh.data.vertices:
        position=vertex.co
        if position.z>height*.88:
            weights=[('Head',1)]
        else:
            arm_factor=max(0,min(1,(abs(position.x)/height-(ratio-.03))/.065))*max(0,min(1,(position.z/height-.60)/.10))
            values=[]
            for bone in bones:
                a=bone.head_local;delta=bone.tail_local-a;t=max(0,min(1,(position-a).dot(delta)/max(delta.length_squared,1e-8)))
                coefficient=arm_factor if any(part in bone.name for part in ['Arm','Hand']) else 1-arm_factor
                values.append((max(.000001,coefficient)/max((position-a-delta*t).length,.008)**4,bone.name))
            values.sort(reverse=True);weights=[(key,value) for value,key in values[:4]]
        for assignment in list(vertex.groups):mesh.vertex_groups[assignment.group].remove([vertex.index])
        total=sum(value for _,value in weights)
        for name,value in weights:mesh.vertex_groups[name].add([vertex.index],value/total,'REPLACE')
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'Import/NPCAnimation'/f'{role}-rigged.blend'))
    report[role]={'arm_joint_x_cm':height*ratio*100,'geometry_changed':False,'vertices':len(mesh.data.vertices)}
(root/'Docs/Characters/NPCAnimation/shoulder-refinement.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
script=(root/'Scripts/export_npc_centimeter_rigs.py').read_text(encoding='utf-8').replace("['Blacksmith','Guard','Market','Innkeeper','Child']","['Blacksmith','Guard','Market','Innkeeper']")
exec(script)



