import bpy
from pathlib import Path
from mathutils import Vector
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation/Child_Sitting.glb'))
scene=bpy.context.scene;scene.frame_set(20)
scene.render.engine='BLENDER_WORKBENCH';scene.display.shading.light='STUDIO';scene.display.shading.color_type='TEXTURE'
scene.render.resolution_x=1000;scene.render.resolution_y=1000;scene.render.resolution_percentage=100
for view,location in [('front',(0,-4,1.0)),('side',(4,0,1.0))]:
 bpy.ops.object.camera_add(location=location);camera=bpy.context.object;camera.rotation_euler=(Vector((0,0,1.05))-camera.location).to_track_quat('-Z','Y').to_euler();camera.data.type='ORTHO';camera.data.ortho_scale=1.85;scene.camera=camera
 scene.render.filepath=str(root/'Docs/Characters/NPCAnimation'/f'seated-review-{view}.png');bpy.ops.render.render(write_still=True)
