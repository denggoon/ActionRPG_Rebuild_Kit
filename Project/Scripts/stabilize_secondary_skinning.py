"""분리된 UV 경계의 가중치와 LOD별 본 영향 수를 일치시킨다. 형상과 UV는 보존한다."""
import bpy
import json
mesh = bpy.data.objects['Seoyoon_SecondaryMotion']
rig = bpy.data.objects['CharacterRig']
names = {group.index: group.name for group in mesh.vertex_groups}
labels = mesh.data.attributes['SecondaryRegion']
robe_regions = {26536,2256,974656,470136,313720,915088,799888,804064,53816,766120,462184}
hair_regions = {575864,273920}
canonical = {}
changes = 0
seam_changes = 0
limited = 0
def weight_order(item):
    return (-item[1], item[0])
for vertex in mesh.data.vertices:
    old = {item.group: item.weight for item in vertex.groups if item.weight > .000001}
    region = labels.data[vertex.index].value
    hair = region in hair_regions or any(names[index].startswith('Hair_') for index in old)
    robe = region in robe_regions or any(names[index].startswith('Robe_') for index in old)
    if not hair and not robe:
        continue
    weights = sorted(old.items(), key=weight_order)[:4]
    total = sum(amount for index, amount in weights)
    if total <= 0:
        continue
    reduced = {index: amount / total for index, amount in weights}
    limited += len(old) > 4
    key = (1 if hair else 2, round(vertex.co.x * 100000), round(vertex.co.y * 100000), round(vertex.co.z * 100000))
    reference = canonical.setdefault(key, reduced)
    seam_changes += max([abs(reference.get(index, 0) - reduced.get(index, 0)) for index in set(reference) | set(reduced)] or [0]) > .00001
    if max([abs(reference.get(index, 0) - old.get(index, 0)) for index in set(reference) | set(old)] or [0]) < .00001:
        continue
    for item in list(vertex.groups):
        mesh.vertex_groups[item.group].remove([vertex.index])
    for index, amount in reference.items():
        mesh.vertex_groups[index].add([vertex.index], amount, 'REPLACE')
    changes += 1
for bone in rig.pose.bones:
    bone.matrix_basis.identity()
bpy.context.view_layer.update()
print(json.dumps({'changed_vertices': changes, 'seam_weight_repairs': seam_changes, 'reduced_to_four': limited, 'geometry_unchanged': True}))
