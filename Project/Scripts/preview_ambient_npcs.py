"""베이크된 대기·인사·앉기 모션을 메시 변형과 함께 비교한다."""
import bpy,json,math
from pathlib import Path
from mathutils import Vector
root=Path('D:/Portfolio/UnrealProjects/MMO')
out=root/'Docs/Characters/NPCAnimation'
scene=bpy.context.scene
for title,entries in [
 ('idle',[('Blacksmith','MaleIdle'),('Guard','MaleIdle'),('Market','FemaleIdle'),('Innkeeper','MaleIdle'),('Child','Sitting')]),
 ('wave',[('Blacksmith','Waving'),('Guard','Waving'),('Market','Waving'),('Innkeeper','Waving'),('Child','Sitting')])]:
    bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
    for i,(role,action) in enumerate(entries):
        before=set(bpy.data.objects)
        bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation'/f'{role}_{action}.glb'))
        for obj in set(bpy.data.objects)-before:
            if not obj.parent: obj.location.x+=i*2.3
    scene.frame_set(30 if title=='idle' else 50)
    bpy.ops.object.camera_add(location=(4.6,-15,3.2))
    camera=bpy.context.object; camera.rotation_euler=(Vector((4.6,0,1))-camera.location).to_track_quat('-Z','Y').to_euler(); camera.data.type='ORTHO'; camera.data.ortho_scale=12.3; scene.camera=camera
    scene.render.engine='BLENDER_WORKBENCH'; scene.display.shading.light='STUDIO'; scene.display.shading.color_type='MATERIAL'
    scene.render.resolution_x=2048; scene.render.resolution_y=650; scene.render.resolution_percentage=100
    scene.render.filepath=str(out/(title+'-preview.png')); bpy.ops.render.render(write_still=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'Import/NPCAnimation'/(title+'-preview.blend')))
# 의자 높이를 좌표 자료로 남긴다.
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation/Chair.glb'))
mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH')
points=[mesh.matrix_world@v.co for v in mesh.data.vertices]
hist={}
for v in points:
    z=round(v.z,2);hist[z]=hist.get(z,0)+1
(out/'chair.json').write_text(json.dumps({'bounds':[[min(v[k] for v in points),max(v[k] for v in points)] for k in range(3)],'heights':sorted(hist.items(),key=lambda x:-x[1])[:25]},indent=2),encoding='utf-8')
