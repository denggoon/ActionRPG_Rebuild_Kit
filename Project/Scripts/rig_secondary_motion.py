"""기존 몸통 골격을 보존하며 머리카락과 로브에 보조 본을 추가한다."""
import bpy
import math
import json
from array import array
from collections import Counter
from mathutils import Vector

mesh = bpy.data.objects["char1"]
rig = next(obj for obj in bpy.context.scene.objects if obj.type == "ARMATURE")
rig.data.pose_position = "REST"
body_reference = {bone.name: tuple(tuple(row) for row in bone.matrix_local) for bone in rig.data.bones if not bone.name.startswith(("Hair_", "Robe_"))}
if mesh.get("original_material"):
    mesh.data.materials[0] = bpy.data.materials[mesh["original_material"]]
labels = array("i", [0]) * len(mesh.data.vertices)
mesh.data.attributes["SecondaryRegion"].data.foreach_get("value", labels)
hair_regions = {575864, 273920}
robe_regions = {26536, 2256, 974656, 470136, 313720, 915088, 799888, 804064, 53816, 766120, 462184}
chains = {}
bpy.ops.object.select_all(action="DESELECT")
rig.select_set(True)
bpy.context.view_layer.objects.active = rig
bpy.ops.object.mode_set(mode="EDIT")
for bone in list(rig.data.edit_bones):
    if bone.name.startswith(("Hair_", "Robe_")):
        rig.data.edit_bones.remove(bone)

def add_chain(name, parent_name, points):
    parent = rig.data.edit_bones[parent_name]
    root = rig.data.edit_bones.new(name + "_Root")
    root.head = points[0] + Vector((0.0, 0.0, 0.015))
    root.tail = points[0]
    root.parent = parent
    root.use_deform = True
    parent = root
    names = []
    for index in range(len(points) - 1):
        bone = rig.data.edit_bones.new(name + f"_{index:02d}")
        bone.head, bone.tail = points[index], points[index + 1]
        bone.parent = parent
        bone.use_connect = True
        bone.use_deform = True
        parent = bone
        names.append(bone.name)
    chains[name] = names

hair_centers = [-0.225, -0.075, 0.075, 0.225]
for index, x in enumerate(hair_centers):
    add_chain(f"Hair_{index}", "Head", [Vector((x, y, z)) for y, z in [(0.045, 1.28), (0.09, 1.12), (0.14, 0.96), (0.16, 0.80)]])
for side, x in [("L", 0.16), ("R", -0.16)]:
    for section, y in [("Front", -0.17), ("Back", 0.10)]:
        add_chain(f"Robe_{side}_{section}", "Hips", [Vector((x * scale, y * scale, z)) for scale, z in [(1.0, 0.82), (1.3, 0.62), (1.65, 0.42), (2.0, 0.22)]])
bpy.ops.object.mode_set(mode="OBJECT")
for name, matrix in body_reference.items():
    assert max(abs(rig.data.bones[name].matrix_local[row][column] - matrix[row][column]) for row in range(4) for column in range(4)) < 0.000001, name
for group in list(mesh.vertex_groups):
    if group.name.startswith(("Hair_", "Robe_")):
        mesh.vertex_groups.remove(group)
for names in chains.values():
    for name in names:
        mesh.vertex_groups.new(name=name)

def clamp(value):
    return max(0.0, min(1.0, value))

def smooth(value):
    value = clamp(value)
    return value * value * (3.0 - 2.0 * value)

def vertical_weights(z, top, step, names):
    value = max(0.0, min(2.0, (top - z) / step))
    first = min(2, math.floor(value))
    ratio = value - first
    return [(names[first], 1.0 - ratio), (names[min(2, first + 1)], ratio)]

totals = Counter()
for vertex, region in zip(mesh.data.vertices, labels):
    if region not in hair_regions and region not in robe_regions:
        continue
    x, y, z = vertex.co
    weights = Counter()
    if region in hair_regions:
        influence = smooth((1.295 - z) / 0.10)
        column = max(0.0, min(3.0, (x - hair_centers[0]) / 0.15))
        first = min(3, math.floor(column))
        ratio = column - first
        for chain_index, side_weight in [(first, 1.0 - ratio), (min(3, first + 1), ratio)]:
            for bone, weight in vertical_weights(z, 1.28, 0.16, chains[f"Hair_{chain_index}"]):
                weights[bone] += influence * side_weight * weight
        weights["Head"] += 1.0 - influence
        totals["hair_vertices"] += 1
    else:
        influence = smooth((0.86 - z) / 0.085)
        left = clamp((x + 0.07) / 0.14)
        front = clamp((-y + 0.035) / 0.09)
        for side, side_weight in [("L", left), ("R", 1.0 - left)]:
            for section, section_weight in [("Front", front), ("Back", 1.0 - front)]:
                for bone, weight in vertical_weights(z, 0.82, 0.20, chains[f"Robe_{side}_{section}"]):
                    weights[bone] += influence * side_weight * section_weight * weight
        weights["Hips"] += 1.0 - influence
        totals["robe_vertices"] += 1
    old_groups = [assignment.group for assignment in vertex.groups]
    for group_index in old_groups:
        mesh.vertex_groups[group_index].remove([vertex.index])
    for bone, weight in weights.items():
        if weight > 0.00001:
            mesh.vertex_groups[bone].add([vertex.index], weight, "REPLACE")
rig.animation_data_clear()
rig.data.pose_position = "POSE"
for bone in rig.pose.bones:
    bone.matrix_basis.identity()
for obj in list(bpy.context.scene.objects):
    if obj not in (rig, mesh):
        bpy.data.objects.remove(obj, do_unlink=True)
bpy.ops.object.select_all(action="DESELECT")
rig.select_set(True)
mesh.select_set(True)
bpy.context.view_layer.objects.active = mesh
rig.name = "CharacterRig"
mesh.name = "Seoyoon_SecondaryMotion"
bpy.ops.wm.save_as_mainfile(filepath="D:/Portfolio/UnrealProjects/MMO/Import/SecondaryMotion/Seoyoon_SecondaryMotion.blend")
bpy.ops.export_scene.gltf(filepath="D:/Portfolio/UnrealProjects/MMO/Import/SecondaryMotion/Seoyoon_SecondaryMotion.glb", export_format="GLB", use_selection=True, export_animations=False, export_all_influences=True, export_attributes=False)
print(json.dumps({"body_bones_preserved": len(body_reference), "total_bones": len(rig.data.bones), "regions": totals, "chains": chains}))
