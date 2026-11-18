"""수정용 Blender 파일에 원본 색상 텍스처를 함께 보관한다."""
import bpy

path = 'D:/Portfolio/UnrealProjects/MMO/SourceArt/Environment/Gates/GateSeparated.blend'
bpy.ops.wm.open_mainfile(filepath=path)
image = bpy.data.images.load('D:/Portfolio/UnrealProjects/MMO/Saved/GateBaseColor.png')
image.pack()
material = bpy.data.materials.new('GateOriginalColor')
material.use_nodes = True
texture = material.node_tree.nodes.new('ShaderNodeTexImage')
texture.image = image
surface = material.node_tree.nodes.get('Principled BSDF')
if surface is None:
    surface = material.node_tree.nodes.new('ShaderNodeBsdfPrincipled')
    output = material.node_tree.nodes.get('Material Output')
    if output is None:
        output = material.node_tree.nodes.new('ShaderNodeOutputMaterial')
    material.node_tree.links.new(surface.outputs['BSDF'], output.inputs['Surface'])
surface.inputs['Roughness'].default_value = .85
material.node_tree.links.new(texture.outputs['Color'], surface.inputs['Base Color'])
for name in ['SM_GateFrame', 'SM_GateDoor']:
    obj = bpy.data.objects[name]
    obj.data.materials.clear()
    obj.data.materials.append(material)
bpy.ops.wm.save_as_mainfile(filepath=path)
