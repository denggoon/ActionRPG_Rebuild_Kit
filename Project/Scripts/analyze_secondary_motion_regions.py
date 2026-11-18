"""연결된 표면 단위로 머리카락과 로브 영역을 판별한다."""
import bpy
from array import array
from collections import Counter
import json

mesh = bpy.data.objects["char1"].data
count = len(mesh.vertices)
parents = list(range(count))
sizes = [1] * count
edges = array("i", [0]) * (len(mesh.edges) * 2)
mesh.edges.foreach_get("vertices", edges)

def root(index):
    while parents[index] != index:
        parents[index] = parents[parents[index]]
        index = parents[index]
    return index

for edge_index in range(0, len(edges), 2):
    first, second = edges[edge_index:edge_index + 2]
    a, b = root(int(first)), root(int(second))
    if a != b:
        if sizes[a] < sizes[b]:
            a, b = b, a
        parents[b] = a
        sizes[a] += sizes[b]
labels = array("i", (root(index) for index in range(count)))
attribute = mesh.attributes.get("SecondaryRegion") or mesh.attributes.new("SecondaryRegion", "INT", "POINT")
attribute.data.foreach_set("value", labels)
coords = array("f", [0]) * (count * 3)
mesh.vertices.foreach_get("co", coords)
counts = Counter(labels)
stats = {component: {"id": component, "vertices": size, "min": [float("inf")] * 3, "max": [-float("inf")] * 3, "sum": [0.0] * 3} for component, size in counts.most_common(50)}
for index, component in enumerate(labels):
    if component in stats:
        entry = stats[component]
        for axis in range(3):
            value = coords[index * 3 + axis]
            entry["min"][axis] = min(entry["min"][axis], value)
            entry["max"][axis] = max(entry["max"][axis], value)
            entry["sum"][axis] += value
summary = []
for entry in stats.values():
    entry["center"] = [value / entry["vertices"] for value in entry.pop("sum")]
    summary.append(entry)
print(json.dumps(summary))
bpy.ops.wm.save_as_mainfile(filepath="D:/Portfolio/UnrealProjects/MMO/Import/SecondaryMotion/Seoyoon_Source.blend")
