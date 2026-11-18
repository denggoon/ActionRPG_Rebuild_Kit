"""원본 배경 모델을 네 방향에서 촬영해 발광 범위를 확인한다."""
import bpy
import json
from pathlib import Path
from mathutils import Vector

out = Path('D:/Portfolio/UnrealProjects/MMO/Saved/NightFixtures')
names = ['medieval_wooden_street_lamp_quad_5k_Import0002', 'guard_post_remesh_35k_Import0006', 'medieval_tavern_remesh_70k_Import0003', 'brazier_remesh_25k_Import0008', 'blue-roof-house-3d_Import0001']
report = {}
for name in names:
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)
    bpy.ops.import_scene.fbx(filepath=str(out / (name + '.fbx')))
    for obj in list(bpy.context.scene.objects):
        if obj.name.startswith(('UCX_', 'UBX_', 'USP_')):
            bpy.data.objects.remove(obj, do_unlink=True)
    objects = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    image_path = out / (name + '_BaseColor.png')
    image = bpy.data.images.load(str(image_path))
    for obj in objects:
        material = bpy.data.materials.new(name + '_inspection')
        material.use_nodes = True
        nodes = material.node_tree.nodes
        nodes.clear()
        texture = nodes.new('ShaderNodeTexImage')
        texture.image = image
        emission = nodes.new('ShaderNodeEmission')
        output = nodes.new('ShaderNodeOutputMaterial')
        material.node_tree.links.new(texture.outputs['Color'], emission.inputs['Color'])
        material.node_tree.links.new(emission.outputs[0], output.inputs['Surface'])
        obj.data.materials.clear()
        obj.data.materials.append(material)
    corners = [obj.matrix_world @ Vector(c) for obj in objects for c in obj.bound_box]
    low = Vector([min(c[i] for c in corners) for i in range(3)])
    high = Vector([max(c[i] for c in corners) for i in range(3)])
    center = (low + high) / 2
    span = max(high - low)
    report[name] = {'low': list(low), 'high': list(high), 'objects': [{'name': o.name, 'matrix': [list(row) for row in o.matrix_world]} for o in objects], 'views': []}
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 1
    scene.render.resolution_x = 800
    scene.render.resolution_y = 800
    scene.render.resolution_percentage = 100
    scene.world.color = (0.08, 0.08, 0.08)
    scene.view_settings.view_transform = 'Standard'
    for index, direction in enumerate([(0,-1,.15), (1,0,.15), (0,1,.15), (-1,0,.15)]):
        data = bpy.data.cameras.new('inspection')
        camera = bpy.data.objects.new('inspection', data)
        scene.collection.objects.link(camera)
        camera.location = center + Vector(direction).normalized() * span * 3
        camera.rotation_euler = (center - camera.location).to_track_quat('-Z', 'Y').to_euler()
        data.type = 'ORTHO'
        data.ortho_scale = span * 1.12
        scene.camera = camera
        scene.render.filepath = str(out / (name + f'_view{index}.png'))
        bpy.ops.render.render(write_still=True)
        report[name]['views'].append({'index': index, 'matrix': [list(row) for row in camera.matrix_world], 'scale': data.ortho_scale})
    bpy.ops.wm.save_as_mainfile(filepath=str(out / (name + '.blend')))
(out / 'source_views.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
