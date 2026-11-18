"""편집용 메시의 영역과 분리된 경계의 가중치를 확인한다."""
import bpy
import json
from pathlib import Path
from collections import Counter

mesh = bpy.data.objects['Seoyoon_SecondaryMotion']
labels = mesh.data.attributes['SecondaryRegion']
counts = Counter(item.value for item in labels.data)
regions = {}
for vertex in mesh.data.vertices:
    region = labels.data[vertex.index].value
    if region not in regions:
        regions[region] = {'count': counts[region], 'min': list(vertex.co), 'max': list(vertex.co), 'weights': Counter()}
    entry = regions[region]
    for axis in range(3):
        entry['min'][axis] = min(entry['min'][axis], vertex.co[axis])
        entry['max'][axis] = max(entry['max'][axis], vertex.co[axis])
    for item in vertex.groups:
        entry['weights'][mesh.vertex_groups[item.group].name] += item.weight
for row in regions.values():
    row['weights'] = row['weights'].most_common(6)
root = Path('D:/Portfolio/UnrealProjects/MMO')
(root / 'Docs/Animation/SurfaceSeams/blend-regions.json').write_text(json.dumps({'file': bpy.data.filepath, 'vertices': len(mesh.data.vertices), 'faces': len(mesh.data.polygons), 'regions': regions}, indent=2), encoding='utf-8')
print('SURFACE_BLEND_INSPECTED', len(mesh.data.vertices), len(regions))
