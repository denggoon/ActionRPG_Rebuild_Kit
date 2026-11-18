"""머리카락을 팔에서 분리하고 뿌리에서 끝까지 가중치를 부드럽게 연결한다."""
import bpy
import math
import json
from collections import Counter

mesh = bpy.data.objects['Seoyoon_SecondaryMotion']
rig = bpy.data.objects['CharacterRig']
labels = mesh.data.attributes['SecondaryRegion']
adjusted = mesh.data.attributes['SecondaryAdjusted']
count = 0
for vertex in mesh.data.vertices:
    names = [mesh.vertex_groups[item.group].name for item in vertex.groups]
    x, y, z = vertex.co
    # 머리 뒷면의 작은 분리 가닥과 두피 경계도 같은 공간 가중치를 사용한다.
    rear_hair = 0.0 < y < .30 and .99 < z < 1.46 and abs(x) < .32
    if labels.data[vertex.index].value not in {575864, 273920} and not any(name.startswith('Hair_') for name in names) and not rear_hair:
        continue
    ratio = max(0.0, min(1.0, (1.34 - z) / .24))
    influence = ratio * ratio * (3.0 - 2.0 * ratio)
    column = max(0.0, min(3.0, (x + .225) / .15))
    first = min(3, math.floor(column))
    side_ratio = column - first
    value = max(0.0, min(2.0, (1.28 - z) / .16))
    row = min(2, math.floor(value))
    row_ratio = value - row
    weights = Counter({'Head': 1.0 - influence})
    for side, amount in [(first, 1.0 - side_ratio), (min(3, first + 1), side_ratio)]:
        weights[f'Hair_{side}_{row:02d}'] += influence * amount * (1.0 - row_ratio)
        weights[f'Hair_{side}_{min(2, row + 1):02d}'] += influence * amount * row_ratio
    for group in [item.group for item in vertex.groups]:
        mesh.vertex_groups[group].remove([vertex.index])
    for name, amount in weights.items():
        if amount > .00001:
            mesh.vertex_groups[name].add([vertex.index], amount, 'REPLACE')
    count += 1
bpy.ops.object.select_all(action='DESELECT')
rig.select_set(True)
mesh.select_set(True)
bpy.context.view_layer.objects.active = mesh
bpy.ops.wm.save_as_mainfile(filepath='D:/Portfolio/UnrealProjects/MMO/Import/SecondaryMotion/Seoyoon_SecondaryMotion.blend')
bpy.ops.export_scene.gltf(filepath='D:/Portfolio/UnrealProjects/MMO/Import/SecondaryMotion/Seoyoon_SecondaryMotion.glb', export_format='GLB', use_selection=True, export_animations=False, export_all_influences=True, export_attributes=False)
print(json.dumps({'smoothed_hair_vertices':count,'root_transition_cm':24}))
