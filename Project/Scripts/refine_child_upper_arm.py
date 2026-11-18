"""메시와 가중치를 유지하면서 소매 아래에 잡힌 관절을 실제 어깨로 옮긴다."""
import bpy,json,shutil
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO');path=root/'Import/NPCAnimation/Child-rigged.blend'
backup=root/'Import/NPCAnimation/Child-before-shoulder-fit.blend'
if not backup.exists():shutil.copy2(path,backup)
bpy.ops.wm.open_mainfile(filepath=str(backup))
mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH');rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
bpy.context.view_layer.objects.active=rig;bpy.ops.object.mode_set(mode='EDIT')
for side,sign in [('Left',1),('Right',-1)]:
    # 팔꿈치와 손목의 기준 위치는 유지해 팔 길이를 임의로 늘리지 않는다.
    arm=rig.data.edit_bones[side+'Arm'];arm.head.x=sign*.143;arm.head.z=1.389
    shoulder=rig.data.edit_bones[side+'Shoulder'];shoulder.head.x=sign*.076;shoulder.head.z=1.398;shoulder.tail=arm.head
bpy.ops.object.mode_set(mode='OBJECT')
changed=0
bpy.ops.wm.save_as_mainfile(filepath=str(path))
(root/'Docs/Characters/NPCAnimation/child-upper-arm-fit.json').write_text(json.dumps({'changed_vertices':changed,'geometry_changed':False,'arm_head_cm':[14.3,0,138.9],'shoulder_head_cm':[7.6,0,139.8]},indent=2),encoding='utf-8')
exec((root/'Scripts/export_seated_npc.py').read_text(encoding='utf-8'))

