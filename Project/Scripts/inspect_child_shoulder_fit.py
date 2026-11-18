import bpy,math
from pathlib import Path
from mathutils import Vector
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.wm.open_mainfile(filepath=str(root/'Import/NPCAnimation/Child-rigged.blend'))
mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH');rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
mat=bpy.data.materials.new('관절 표시');mat.diffuse_color=(1,.02,.02,1)
for name in ['LeftArm','LeftForeArm','LeftHand','RightArm','RightForeArm','RightHand','Neck']:
 p=rig.data.bones[name].head_local.copy();p.y=-.3
 bpy.ops.mesh.primitive_uv_sphere_add(segments=16,ring_count=8,radius=.015,location=p);bpy.context.object.data.materials.append(mat)
scene=bpy.context.scene;scene.render.engine='BLENDER_WORKBENCH';scene.display.shading.light='STUDIO';scene.display.shading.color_type='MATERIAL'
bpy.ops.object.camera_add(location=(0,-4,1.15));cam=bpy.context.object;cam.rotation_euler=(Vector((0,0,1.15))-cam.location).to_track_quat('-Z','Y').to_euler();cam.data.type='ORTHO';cam.data.ortho_scale=1.8;scene.camera=cam
scene.render.resolution_x=1000;scene.render.resolution_y=1000;scene.render.resolution_percentage=100
scene.render.filepath=str(root/'Docs/Characters/NPCAnimation/child-rest-joints.png');bpy.ops.render.render(write_still=True)
