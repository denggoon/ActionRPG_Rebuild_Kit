"""백그라운드 Blender에서 원본 FBX 미리보기만 렌더링한다. 원본은 저장하지 않는다."""
import bpy
import json
from pathlib import Path
from mathutils import Vector

root = Path('D:/Portfolio/UnrealProjects/MMO')
source = Path('D:/Portfolio/UnrealProjects/MMO_Unreal/Resources/Models/chr_With')
output = root / 'Docs/Characters/With/Preview'
output.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.cycles.samples = 24
scene.cycles.use_denoising = True
scene.render.resolution_x = 400
scene.render.resolution_y = 560
scene.render.resolution_percentage = 100
scene.render.film_transparent = True
scene.render.image_settings.file_format = 'PNG'
scene.render.image_settings.color_mode = 'RGBA'
scene.render.image_settings.compression = 65
scene.world = bpy.data.worlds.new('미리보기 환경')
scene.world.use_nodes = True
scene.world.node_tree.nodes.get('Background').inputs['Color'].default_value = (.45,.5,.6,1)
scene.world.node_tree.nodes.get('Background').inputs['Strength'].default_value = .65
camera_data = bpy.data.cameras.new('미리보기 카메라')
camera = bpy.data.objects.new('미리보기 카메라', camera_data)
scene.collection.objects.link(camera)
camera.location = (2.5,-8,2.8)
camera.rotation_euler = (Vector((0,0,1.0))-camera.location).to_track_quat('-Z','Y').to_euler()
camera_data.type = 'ORTHO'
camera_data.ortho_scale = 2.5
scene.camera = camera
for name, location, power, size in [('정면', (2,-4,5), 600, 4), ('보조', (-3,-2,3), 350, 3), ('윤곽', (1,3,4), 650, 3)]:
    light_data = bpy.data.lights.new(name, 'AREA')
    light_data.energy = power
    light_data.shape = 'DISK'
    light_data.size = size
    light = bpy.data.objects.new(name,light_data)
    scene.collection.objects.link(light)
    light.location = location
    light.rotation_euler = (Vector((0,0,1))-light.location).to_track_quat('-Z','Y').to_euler()
materials = {}
for part in ['face','hair','lo','up']:
    mat = bpy.data.materials.new('미리보기_' + part)
    mat.use_nodes = True
    shader = mat.node_tree.nodes.get('Principled BSDF')
    for channel, socket in [('BaseColor','Base Color'),('metallic','Metallic'),('roughness','Roughness'),('Normal','Normal')]:
        image = bpy.data.images.load(str(source/'SM_Character_3_5.fbm'/(part+'_'+channel+'.png')),check_existing=True)
        if channel != 'BaseColor':
            image.colorspace_settings.name = 'Non-Color'
        node = mat.node_tree.nodes.new('ShaderNodeTexImage')
        node.image = image
        if channel == 'Normal':
            normal = mat.node_tree.nodes.new('ShaderNodeNormalMap')
            mat.node_tree.links.new(node.outputs['Color'],normal.inputs['Color'])
            mat.node_tree.links.new(normal.outputs['Normal'],shader.inputs[socket])
        else:
            mat.node_tree.links.new(node.outputs['Color'],shader.inputs[socket])
    materials[part] = mat
meshes = []
rows = []
for suffix in ['3_5','4_0','4_3','4_5']:
    old = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=str(source/('SM_Character_'+suffix+'.fbx')),use_anim=False)
    imported = [obj for obj in bpy.data.objects if obj not in old and obj.type == 'MESH']
    assert len(imported) == 1
    obj = imported[0]
    dimensions = list(obj.dimensions)
    bounds = [obj.matrix_world @ Vector(corner) for corner in obj.bound_box]
    low = Vector(tuple(min(v[i] for v in bounds) for i in range(3)))
    high = Vector(tuple(max(v[i] for v in bounds) for i in range(3)))
    factor = 2/(high.z-low.z)
    obj.scale *= factor
    obj.location -= Vector(((low.x+high.x)*.5,(low.y+high.y)*.5,low.z))*factor
    for slot in obj.material_slots:
        token = next(part for part in materials if part in slot.material.name.lower())
        slot.material = materials[token]
    obj.hide_render = True
    meshes.append(obj)
    rows.append({'file': suffix, 'dimensions_blender': dimensions, 'vertices': len(obj.data.vertices), 'polygons': len(obj.data.polygons), 'armature_modifiers': sum(m.type=='ARMATURE' for m in obj.modifiers)})
for obj, suffix in zip(meshes,['3_5','4_0','4_3','4_5']):
    obj.hide_render = False
    scene.render.filepath = str(output/('With_'+suffix+'.png'))
    bpy.ops.render.render(write_still=True)
    obj.hide_render = True
(output/'geometry.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
print('WITH_PREVIEW_COMPLETE')
