"""언리얼에서 베이크한 관절 포즈로 실제 스키닝 표면을 확인한다."""
import bpy,json
from pathlib import Path
from mathutils import Vector,Matrix,Quaternion
root=Path('D:/Portfolio/UnrealProjects/MMO');source=Path('D:/Portfolio/UnrealProjects/MMO_Unreal/Resources/Models/chr_With/SM_Character_3_5.fbm')
data=json.loads((root/'Saved/WithPosePreview.json').read_text(encoding='utf-8'))
bpy.ops.wm.open_mainfile(filepath=str(root/'Import/With/With_4_3.blend'))
scene=bpy.context.scene;arm=next(o for o in scene.objects if o.type=='ARMATURE');mesh=next(o for o in scene.objects if o.type=='MESH')
rest={b.name:b.matrix_local.copy() for b in arm.data.bones};reflect=Matrix.Diagonal((1,-1,1))
for slot in mesh.material_slots:
    part=next(p for p in ['face','hair','lo','up'] if p in slot.material.name.lower());mat=bpy.data.materials.new('미리보기_'+part);mat.use_nodes=True
    shader=next((n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED'),None)
    if shader is None:
        shader=mat.node_tree.nodes.new('ShaderNodeBsdfPrincipled')
        sink=mat.node_tree.nodes.new('ShaderNodeOutputMaterial');mat.node_tree.links.new(shader.outputs[0],sink.inputs['Surface'])
    for channel,socket in [('BaseColor','Base Color'),('Normal','Normal'),('metallic','Metallic'),('roughness','Roughness')]:
        image=bpy.data.images.load(str(source/(part+'_'+channel+'.png')),check_existing=True)
        if channel!='BaseColor':image.colorspace_settings.name='Non-Color'
        node=mat.node_tree.nodes.new('ShaderNodeTexImage');node.image=image
        if channel=='Normal':
            normal=mat.node_tree.nodes.new('ShaderNodeNormalMap');mat.node_tree.links.new(node.outputs['Color'],normal.inputs['Color']);mat.node_tree.links.new(normal.outputs['Normal'],shader.inputs[socket])
        else:mat.node_tree.links.new(node.outputs['Color'],shader.inputs[socket])
    slot.material=mat
scene.render.engine='CYCLES';scene.cycles.samples=20;scene.cycles.use_denoising=True
scene.render.resolution_x=400;scene.render.resolution_y=560;scene.render.resolution_percentage=100;scene.render.film_transparent=True
scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
scene.world=bpy.data.worlds.new('검수 환경');scene.world.use_nodes=True
background=scene.world.node_tree.nodes.new('ShaderNodeBackground');background.inputs['Strength'].default_value=.65
world_output=scene.world.node_tree.nodes.new('ShaderNodeOutputWorld');scene.world.node_tree.links.new(background.outputs[0],world_output.inputs[0])
camera=bpy.data.objects.new('검수 카메라',bpy.data.cameras.new('검수 카메라'));scene.collection.objects.link(camera);scene.camera=camera;camera.data.type='ORTHO';camera.data.ortho_scale=235
for position,power in [((200,-400,500),6000000),((-300,-200,300),3500000),((100,300,400),6500000)]:
    light=bpy.data.objects.new('검수 조명',bpy.data.lights.new('검수 조명','AREA'));scene.collection.objects.link(light);light.location=position;light.data.energy=power;light.data.shape='DISK';light.data.size=400;light.rotation_euler=(Vector((0,0,85))-light.location).to_track_quat('-Z','Y').to_euler()
output=root/'Docs/Characters/With/Preview/Motion';output.mkdir(parents=True,exist_ok=True)
for label,pose in data['samples'].items():
    for name,item in pose.items():
        if name not in rest:continue
        reference=data['reference'][name]
        delta=reflect@(Quaternion(item['q'])@Quaternion(reference['q']).inverted()).to_matrix()@reflect
        matrix=(delta@rest[name].to_3x3()).to_4x4();matrix.translation=reflect@Vector(item['p']);arm.pose.bones[name].matrix=matrix
        bpy.context.view_layer.update()
    camera.location=(200,-800,260);camera.rotation_euler=(Vector((0,0,85))-camera.location).to_track_quat('-Z','Y').to_euler()
    scene.render.filepath=str(output/(label+'.png'));bpy.ops.render.render(write_still=True)
print('WITH_MOTION_PREVIEW_COMPLETE')
