import bpy,math
from pathlib import Path
from mathutils import Vector
root=Path(r'D:/Portfolio/UnrealProjects/MMO')
out=root/'Docs/Combat/GuardPlan/LayerPreview';out.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
def load(name):
    previous=set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=str(Path(r'D:/Portfolio/UnrealProjects/Animations')/(name+'.fbx')))
    objects=set(bpy.data.objects)-previous
    return next(o for o in objects if o.type=='ARMATURE'),objects
idle,idle_objects=load('Great Sword Blocking Idle')
walk,walk_objects=load('Great Sword Walk')
base,base_objects=load('Great Sword Blocking Idle')
for obj in idle_objects|walk_objects: obj.hide_render=True
base.animation_data_clear()
scene=bpy.context.scene
scene.render.engine='CYCLES';scene.cycles.samples=8;scene.cycles.use_denoising=True
scene.render.resolution_x=480;scene.render.resolution_y=480;scene.render.resolution_percentage=100
scene.world=bpy.data.worlds.new('World');scene.world.use_nodes=True;scene.world.node_tree.nodes['Background'].inputs[0].default_value=(.045,.06,.09,1);scene.world.node_tree.nodes['Background'].inputs[1].default_value=.6
mat=bpy.data.materials.new('Preview');mat.use_nodes=True;node=mat.node_tree.nodes.get('Principled BSDF');node.inputs['Base Color'].default_value=(.53,.59,.67,1);node.inputs['Roughness'].default_value=.72
for obj in base_objects:
    if obj.type=='MESH':
        obj.data.materials.clear();obj.data.materials.append(mat)
        for p in obj.data.polygons:p.material_index=0
hip=next(b.name for b in base.pose.bones if b.name.endswith('Hips'))
scene.frame_set(1);scene.view_layers[0].update()
initial=base.matrix_world@base.pose.bones[hip].head
upper=set()
for bone in base.pose.bones:
    node=bone
    while node:
        if node.name.split(':')[-1]=='Spine':upper.add(bone.name);break
        node=node.parent
center=Vector((initial.x,initial.y,.95))
bpy.ops.object.camera_add(location=center+Vector((2.4,-4,1.2)))
camera=bpy.context.object;camera.rotation_euler=(center-camera.location).to_track_quat('-Z','Y').to_euler();camera.data.type='ORTHO';camera.data.ortho_scale=2.4;scene.camera=camera
for pos,energy in [((3,-4,6),1000),((-3,-2,3),500)]:
    bpy.ops.object.light_add(type='AREA',location=pos);light=bpy.context.object;light.data.energy=energy;light.data.size=4
for i in range(26):
    # 원본 리그에서 상체와 하체의 로컬 자세를 읽어 별도의 검토용 리그에 합친다.
    time=i/20
    scene.frame_set(1)
    idle_frame=1+(time*30)%29;walk_frame=1+(time*30)%39
    scene.frame_set(int(idle_frame),subframe=idle_frame%1)
    upper_pose={b.name:b.matrix_basis.copy() for b in idle.pose.bones}
    scene.frame_set(int(walk_frame),subframe=walk_frame%1)
    lower_pose={b.name:b.matrix_basis.copy() for b in walk.pose.bones}
    for bone in base.pose.bones:bone.matrix_basis=(upper_pose if bone.name in upper else lower_pose)[bone.name]
    scene.view_layers[0].update()
    current=base.matrix_world@base.pose.bones[hip].head
    target=base.matrix_world.inverted()@Vector((initial.x,initial.y,current.z))
    matrix=base.pose.bones[hip].matrix.copy();matrix.translation=target;base.pose.bones[hip].matrix=matrix
    scene.view_layers[0].update()
    scene.render.filepath=str(out/(f'{i:03}.png'))
    bpy.ops.render.render(write_still=True)
print('GUARD_LAYER_PREVIEW_DONE',flush=True)

