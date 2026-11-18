"""여관주인의 원본 기준 자세와 대기 자세를 같은 시점에서 비교한다."""
import bpy
from pathlib import Path
from mathutils import Vector
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation/Innkeeper_MaleIdle.glb'))
rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
scene=bpy.context.scene;scene.frame_set(20)
scene.render.engine='BLENDER_WORKBENCH';scene.display.shading.light='STUDIO';scene.display.shading.color_type='MATERIAL'
scene.render.resolution_x=1000;scene.render.resolution_y=1000;scene.render.resolution_percentage=100
bpy.ops.object.camera_add(location=(0,-4,1.1));camera=bpy.context.object;camera.rotation_euler=(Vector((0,0,1.05))-camera.location).to_track_quat('-Z','Y').to_euler();camera.data.type='ORTHO';camera.data.ortho_scale=2.2;scene.camera=camera
for label,position in [('idle','POSE'),('rest','REST')]:
    rig.data.pose_position=position;bpy.context.view_layer.update()
    scene.render.filepath=str(root/'Docs/Characters/NPCAnimation'/f'innkeeper-arm-{label}.png');bpy.ops.render.render(write_still=True)
