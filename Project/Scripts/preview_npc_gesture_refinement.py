"""수정한 무릎 차기와 고개 끄덕임의 측면 움직임을 렌더링한다."""
import bpy,json
from pathlib import Path
from mathutils import Vector
root=Path('D:/Portfolio/UnrealProjects/MMO')
out=root/'Docs/Characters/NPCAnimation/GesturePreview';out.mkdir(exist_ok=True)
for label,filename in [('child-knee-swing','Child_Sitting'),('market-nod','Market_Acknowledging')]:
    bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
    bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation'/(filename+'.glb')))
    rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
    start,end=rig.animation_data.action.frame_range
    scene=bpy.context.scene;scene.render.engine='BLENDER_WORKBENCH';scene.display.shading.light='STUDIO';scene.display.shading.color_type='MATERIAL'
    scene.render.resolution_x=600;scene.render.resolution_y=720;scene.render.resolution_percentage=100
    bpy.ops.object.camera_add(location=(4,0,.9));camera=bpy.context.object;camera.rotation_euler=(Vector((0,0,.9))-camera.location).to_track_quat('-Z','Y').to_euler();camera.data.type='ORTHO';camera.data.ortho_scale=2.35;scene.camera=camera
    paths=[]
    for i in range(32):
        frame=start+(end-start)*i/32;scene.frame_set(int(frame),subframe=frame%1)
        path=out/f'{label}-{i:02d}.png';scene.render.filepath=str(path);bpy.ops.render.render(write_still=True);paths.append(str(path))
    (out/(label+'.json')).write_text(json.dumps({'paths':paths,'duration_ms':round((end-start)/scene.render.fps/32*1000)}),encoding='utf-8')
