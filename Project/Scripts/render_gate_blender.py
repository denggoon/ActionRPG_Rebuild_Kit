import bpy, sys
from mathutils import Vector
opened = '--open' in sys.argv
candidate = '--candidate' in sys.argv
bpy.ops.wm.open_mainfile(filepath='D:/Portfolio/UnrealProjects/MMO/Saved/GateFinishCandidate.blend' if candidate else ('D:/Portfolio/UnrealProjects/MMO/Saved/GateSeparated.blend' if opened else 'D:/Portfolio/UnrealProjects/MMO/Saved/GateOriginal.blend'))
image = bpy.data.images.load('D:/Portfolio/UnrealProjects/MMO/Saved/GateBaseColor.png')
for obj in bpy.data.objects:
    if obj.type != 'MESH' or obj.name.startswith('UCX') or (opened and obj.name not in ['SM_GateFrame','SM_GateDoor']):
        obj.hide_render = True
        continue
    mat = bpy.data.materials.new('GatePreview')
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    nodes.clear()
    tex = nodes.new('ShaderNodeTexImage')
    tex.image = image
    emission = nodes.new('ShaderNodeEmission')
    out = nodes.new('ShaderNodeOutputMaterial')
    mat.node_tree.links.new(tex.outputs['Color'], emission.inputs['Color'])
    mat.node_tree.links.new(emission.outputs[0], out.inputs['Surface'])
    obj.data.materials.clear()
    obj.data.materials.append(mat)
    if opened and obj.name == 'SM_GateDoor':
        obj.location.z += .25365854
camera_data = bpy.data.cameras.new('PreviewCamera')
camera = bpy.data.objects.new('PreviewCamera', camera_data)
bpy.context.collection.objects.link(camera)
rear = '--rear' in sys.argv
camera.location = ((-.7,1.2,-.12) if rear else (.7,-1.2,-.12)) if candidate else (0,-4,0)
target = Vector((-.03,0,-.22)) if candidate else Vector((0,0,0))
camera.rotation_euler = (target-camera.location).to_track_quat('-Z','Y').to_euler()
camera_data.type = 'ORTHO'
camera_data.ortho_scale = 1.1 if candidate else 2.05
scene = bpy.context.scene
scene.camera = camera
scene.render.engine = 'BLENDER_EEVEE'
scene.render.resolution_x = 1200 if candidate else 1600
scene.render.resolution_y = 1000 if candidate else 900
scene.render.resolution_percentage = 100
scene.view_settings.view_transform = 'Standard'
scene.render.image_settings.file_format = 'PNG'
scene.render.filepath = ('D:/Portfolio/UnrealProjects/MMO/Saved/GateCandidateRear.png' if rear else 'D:/Portfolio/UnrealProjects/MMO/Saved/GateCandidateFront.png') if candidate else ('D:/Portfolio/UnrealProjects/MMO/Saved/GateOpenPreview.png' if opened else 'D:/Portfolio/UnrealProjects/MMO/Saved/GateFront.png')
bpy.ops.render.render(write_still=True)
