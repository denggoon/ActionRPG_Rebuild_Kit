"""보조 리깅 후보 영역을 색으로 표시한다."""
import bpy
from array import array

obj = bpy.data.objects["char1"]
mesh = obj.data
hair = {575864, 273920}
robe = {26536, 2256, 974656, 470136, 313720, 915088, 799888, 804064, 53816, 766120, 462184}
labels = array("i", [0]) * len(mesh.vertices)
mesh.attributes["SecondaryRegion"].data.foreach_get("value", labels)
colors = array("f")
for region in labels:
    colors.extend((0.1, 0.8, 0.1, 1.0) if region in hair else (0.8, 0.05, 0.1, 1.0) if region in robe else (0.22, 0.22, 0.22, 1.0))
attribute = mesh.color_attributes.get("SecondaryPreview") or mesh.color_attributes.new("SecondaryPreview", "FLOAT_COLOR", "POINT")
attribute.data.foreach_set("color", colors)
material = bpy.data.materials.get("SecondaryRegionPreview") or bpy.data.materials.new("SecondaryRegionPreview")
material.use_nodes = True
material.node_tree.nodes.clear()
color = material.node_tree.nodes.new("ShaderNodeVertexColor")
color.layer_name = "SecondaryPreview"
output = material.node_tree.nodes.new("ShaderNodeOutputMaterial")
emission = material.node_tree.nodes.new("ShaderNodeEmission")
material.node_tree.links.new(color.outputs["Color"], emission.inputs["Color"])
material.node_tree.links.new(emission.outputs[0], output.inputs["Surface"])
obj["original_material"] = obj.data.materials[0].name
obj.data.materials[0] = material
print("초록색: 머리카락 후보, 빨간색: 로브 후보")
