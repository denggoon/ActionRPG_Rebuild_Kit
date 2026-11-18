"""현재 Sitting 모션의 스킨 행렬로 앉기 전용 치마 형태를 미리 점검한다."""
import bpy,json
from pathlib import Path
from mathutils import Matrix,Vector
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation/Child_Sitting.glb'))
arm=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE');bpy.context.scene.frame_set(30)
deforms={bone.name:arm.matrix_world@arm.pose.bones[bone.name].matrix@bone.matrix_local.inverted()@arm.matrix_world.inverted() for bone in arm.data.bones}
bpy.ops.wm.open_mainfile(filepath=str(root/'Import/NPCAnimation/Child-seated-cloth.blend'))
mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH')
for vertex in mesh.data.vertices:
    point=Vector((0,0,0));total=0
    for assignment in vertex.groups:
        name=mesh.vertex_groups[assignment.group].name
        if name in deforms:point+=(deforms[name]@vertex.co)*assignment.weight;total+=assignment.weight
    if total:vertex.co=point/total
for mod in list(mesh.modifiers):mesh.modifiers.remove(mod)
mesh.parent=None;mesh.matrix_world=Matrix.Identity(4)
scene=bpy.context.scene;scene.render.engine='BLENDER_WORKBENCH';scene.display.shading.light='STUDIO';scene.display.shading.color_type='TEXTURE'
scene.render.resolution_x=1000;scene.render.resolution_y=1000;scene.render.resolution_percentage=100
for view,position in [('front',(0,-4,1.1)),('side',(4,-.1,1.1))]:
    bpy.ops.object.camera_add(location=position);camera=bpy.context.object;camera.rotation_euler=(Vector((0,-.2,1.0))-camera.location).to_track_quat('-Z','Y').to_euler();camera.data.type='ORTHO';camera.data.ortho_scale=2.0;scene.camera=camera
    scene.render.filepath=str(root/'Docs/Characters/NPCAnimation'/('seated-cloth-'+view+'.png'));bpy.ops.render.render(write_still=True)
