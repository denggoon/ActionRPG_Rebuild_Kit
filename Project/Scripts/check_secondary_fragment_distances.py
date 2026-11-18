"""작은 머리카락 조각이 본체 표면에 인접하는지 검사한다."""
import bpy
import json
from collections import Counter
from mathutils import kdtree

mesh = bpy.data.objects["Seoyoon_SecondaryMotion"]
labels = mesh.data.attributes["SecondaryRegion"]
hair = {575864, 273920}
indices = [vertex.index for vertex in mesh.data.vertices if labels.data[vertex.index].value in hair]
tree = kdtree.KDTree(len(indices))
for index in indices:
    tree.insert(mesh.data.vertices[index].co, index)
tree.balance()
stats = {}
for vertex in mesh.data.vertices:
    region = labels.data[vertex.index].value
    if region in hair:
        continue
    x, y, z = vertex.co
    if .80 < z < 1.30 and .03 < y < .28 and abs(x) < .34:
        nearest, index, distance = tree.find(vertex.co)
        if distance < .02:
            entry = stats.setdefault(region, {"id": region, "count": 0, "near": 0, "min": 1.0, "max": 0.0})
            entry["count"] += 1
            entry["near"] += distance < .008
            entry["min"] = min(entry["min"], distance)
            entry["max"] = max(entry["max"], distance)
print(json.dumps(list(stats.values())))
