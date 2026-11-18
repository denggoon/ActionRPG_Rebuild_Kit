"""머리카락 뿌리의 원본 가중치를 보존하고 고립된 작은 가닥을 정리한다."""
import bpy
import json
from collections import Counter
from mathutils import Vector, kdtree

mesh = bpy.data.objects["Seoyoon_SecondaryMotion"]
rig = bpy.data.objects["CharacterRig"]
before = set(bpy.context.scene.objects)
bpy.ops.import_scene.gltf(filepath="D:/Portfolio/UnrealProjects/MMO/Import/UnityTestLevel/Seoyoon_RunLoop.glb")
source = next(obj for obj in bpy.context.scene.objects if obj not in before and obj.type == "MESH" and len(obj.data.vertices) == len(mesh.data.vertices))
labels = mesh.data.attributes["SecondaryRegion"]
adjusted = mesh.data.attributes["SecondaryAdjusted"]
hair = {575864, 273920}
tree_indices = [vertex.index for vertex in mesh.data.vertices if labels.data[vertex.index].value in hair]
tree = kdtree.KDTree(len(tree_indices))
for index in tree_indices:
    tree.insert(mesh.data.vertices[index].co, index)
tree.balance()
root_count = 0
for vertex in mesh.data.vertices:
    if not adjusted.data[vertex.index].value:
        continue
    current = [(mesh.vertex_groups[item.group].name, item.weight) for item in vertex.groups]
    secondary = [(name, weight) for name, weight in current if name.startswith("Hair_")]
    amount = sum(weight for name, weight in secondary)
    if amount >= .99999 or not all(name.startswith("Hair_") or name == "Head" for name, weight in current):
        continue
    original = [(source.vertex_groups[item.group].name, item.weight * (1.0 - amount)) for item in source.data.vertices[vertex.index].groups]
    groups = [item.group for item in vertex.groups]
    for group in groups:
        mesh.vertex_groups[group].remove([vertex.index])
    for name, weight in secondary + original:
        if weight > .00001:
            mesh.vertex_groups[name].add([vertex.index], weight, "ADD")
    root_count += 1

pieces = {}
for vertex in mesh.data.vertices:
    region = labels.data[vertex.index].value
    if region not in hair:
        pieces.setdefault(region, []).append(vertex.index)
snapped = 0
maximum_shift = 0.0
for region, indices in pieces.items():
    if len(indices) >= 2000:
        continue
    center = sum((mesh.data.vertices[index].co for index in indices), Vector()) / len(indices)
    if not (.80 < center.z < 1.28 and .04 < center.y < .28 and abs(center.x) < .34):
        continue
    arm_weight = sum(item.weight for index in indices for item in source.data.vertices[index].groups if source.vertex_groups[item.group].name in {"LeftArm", "RightArm", "LeftShoulder", "RightShoulder"}) / len(indices)
    if arm_weight < .75:
        continue
    nearest, anchor, distance = tree.find(center)
    if not (.015 < distance < .15):
        continue
    shift = nearest - center
    weights = [(item.group, item.weight) for item in mesh.data.vertices[anchor].groups]
    for index in indices:
        vertex = mesh.data.vertices[index]
        vertex.co += shift
        groups = [item.group for item in vertex.groups]
        for group in groups:
            mesh.vertex_groups[group].remove([index])
        for group, weight in weights:
            mesh.vertex_groups[group].add([index], weight, "REPLACE")
        adjusted.data[index].value = 3
    snapped += len(indices)
    maximum_shift = max(maximum_shift, distance)
for obj in list(bpy.context.scene.objects):
    if obj not in before:
        bpy.data.objects.remove(obj, do_unlink=True)
bpy.ops.object.select_all(action="DESELECT")
rig.select_set(True)
mesh.select_set(True)
bpy.context.view_layer.objects.active = mesh
bpy.ops.wm.save_as_mainfile(filepath="D:/Portfolio/UnrealProjects/MMO/Import/SecondaryMotion/Seoyoon_SecondaryMotion.blend")
bpy.ops.export_scene.gltf(filepath="D:/Portfolio/UnrealProjects/MMO/Import/SecondaryMotion/Seoyoon_SecondaryMotion.glb", export_format="GLB", use_selection=True, export_animations=False, export_all_influences=True, export_attributes=False)
print(json.dumps({"root_blend_vertices": root_count, "attached_fragment_vertices": snapped, "max_fragment_shift_m": maximum_shift}))
