"""UV 경계와 작은 분리 조각에 인접 표면의 보조 가중치를 전달한다."""
import bpy
import json
from mathutils import kdtree
from collections import Counter

mesh = bpy.data.objects["Seoyoon_SecondaryMotion"]
rig = bpy.data.objects["CharacterRig"]
labels = mesh.data.attributes["SecondaryRegion"]
regions = {575864, 273920, 26536, 2256, 974656, 470136, 313720, 915088, 799888, 804064, 53816, 766120, 462184}
counts = Counter(item.value for item in labels.data)
indices = [vertex.index for vertex in mesh.data.vertices if labels.data[vertex.index].value in regions]
tree = kdtree.KDTree(len(indices))
for index in indices:
    tree.insert(mesh.data.vertices[index].co, index)
tree.balance()
attribute = mesh.data.attributes.get("SecondaryAdjusted") or mesh.data.attributes.new("SecondaryAdjusted", "INT", "POINT")
changed = 0
maximum_distance = 0.0
for vertex in mesh.data.vertices:
    region = labels.data[vertex.index].value
    if region in regions:
        attribute.data[vertex.index].value = 1
        continue
    nearest, index, distance = tree.find(vertex.co)
    # 같은 위치의 UV 중복 정점과 인접한 작은 조각만 대상으로 한다.
    if distance > 0.00002 and not (counts[region] < 2000 and distance < 0.004):
        continue
    source_weights = [(assignment.group, assignment.weight) for assignment in mesh.data.vertices[index].groups]
    old_groups = [assignment.group for assignment in vertex.groups]
    for group in old_groups:
        mesh.vertex_groups[group].remove([vertex.index])
    for group, weight in source_weights:
        mesh.vertex_groups[group].add([vertex.index], weight, "REPLACE")
    attribute.data[vertex.index].value = 2
    changed += 1
    maximum_distance = max(maximum_distance, distance)
bpy.ops.object.select_all(action="DESELECT")
rig.select_set(True)
mesh.select_set(True)
bpy.context.view_layer.objects.active = mesh
bpy.ops.wm.save_as_mainfile(filepath="D:/Portfolio/UnrealProjects/MMO/Import/SecondaryMotion/Seoyoon_SecondaryMotion.blend")
bpy.ops.export_scene.gltf(filepath="D:/Portfolio/UnrealProjects/MMO/Import/SecondaryMotion/Seoyoon_SecondaryMotion.glb", export_format="GLB", use_selection=True, export_animations=False, export_all_influences=True, export_attributes=False)
print(json.dumps({"transferred_vertices": changed, "maximum_distance_m": maximum_distance}))
