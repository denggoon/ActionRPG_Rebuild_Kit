"""주요 표면 밖의 작은 머리카락 조각을 확인한다."""
import bpy
from collections import Counter
import json

mesh = bpy.data.objects["Seoyoon_SecondaryMotion"]
attribute = mesh.data.attributes["SecondaryRegion"]
stats = {}
for vertex in mesh.data.vertices:
    region = attribute.data[vertex.index].value
    if region in {575864, 273920}:
        continue
    x, y, z = vertex.co
    if not (.82 < z < 1.30 and .055 < y < .28 and abs(x) < .34):
        continue
    entry = stats.setdefault(region, {"region": region, "count": 0, "groups": Counter(), "center": [0, 0, 0]})
    entry["count"] += 1
    for axis in range(3):
        entry["center"][axis] += vertex.co[axis]
    for assignment in vertex.groups:
        entry["groups"][mesh.vertex_groups[assignment.group].name] += assignment.weight
result = []
def largest_first(item):
    return -item["count"]

for entry in sorted(stats.values(), key=largest_first)[:30]:
    entry["center"] = [value / entry["count"] for value in entry["center"]]
    entry["groups"] = entry["groups"].most_common(3)
    result.append(entry)
print(json.dumps(result))
