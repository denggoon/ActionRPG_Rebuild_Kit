"""머리의 어깨 가중치를 제거하고 목 경계만 부드럽게 연결한다."""
import bpy
import json

mesh = bpy.data.objects['Seoyoon_SecondaryMotion']
rig = bpy.data.objects['CharacterRig']
changed = 0
for vertex in mesh.data.vertices:
    weights = {mesh.vertex_groups[item.group].name: item.weight for item in vertex.groups}
    if vertex.co.z <= 1.40 or weights.get('Head', 0) < .05:
        continue
    ratio = max(0.0, min(1.0, (vertex.co.z - 1.40) / .06))
    blend = ratio * ratio * (3.0 - 2.0 * ratio)
    updated = {name: amount * (1 - blend) for name, amount in weights.items()}
    updated['Head'] = updated.get('Head', 0) + blend
    for item in list(vertex.groups):
        mesh.vertex_groups[item.group].remove([vertex.index])
    for name, amount in updated.items():
        if amount > .000001:
            mesh.vertex_groups[name].add([vertex.index], amount, 'REPLACE')
    changed += 1
bpy.context.view_layer.update()
print(json.dumps({'head_weight_vertices': changed, 'head_rigid_above_m': 1.46, 'neck_transition_m': [1.40, 1.46]}))
