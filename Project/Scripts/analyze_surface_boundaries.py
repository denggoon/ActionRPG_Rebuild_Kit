"""위치가 겹치는 경계와 원본 가중치의 차이를 조사한다."""
import bpy
import json
from pathlib import Path
from collections import Counter

root = Path('D:/Portfolio/UnrealProjects/MMO')
mesh = bpy.data.objects['Seoyoon_SecondaryMotion']
with bpy.data.libraries.load(str(root / 'Import/SecondaryMotion/Seoyoon_Source.blend'), link=False) as (source, target):
    print('SOURCE_OBJECTS', source.objects)
    target.objects = source.objects
original = next(obj for obj in target.objects if obj and obj.type == 'MESH' and len(obj.data.vertices) == len(mesh.data.vertices))
assert max((mesh.data.vertices[i].co - original.data.vertices[i].co).length for i in range(0, len(mesh.data.vertices), 100)) < 0.051
groups = {}
for v in mesh.data.vertices:
    key = tuple(round(a * 100000) for a in v.co)
    groups.setdefault(key, []).append(v.index)
def weights(obj, index):
    return {obj.vertex_groups[item.group].name: round(item.weight, 6) for item in obj.data.vertices[index].groups if item.weight > .00001}
rows=[]
for ids in groups.values():
    if len(ids) < 2: continue
    current = [weights(mesh,i) for i in ids]
    if all(value == current[0] for value in current): continue
    v=mesh.data.vertices[ids[0]]
    if .8 < v.co.z < 1.52:
        rows.append({'ids':ids,'position':list(v.co),'regions':[mesh.data.attributes['SecondaryRegion'].data[i].value for i in ids], 'current':current, 'original':[weights(original,i) for i in ids], 'normal_dot_min':min(v.normal.dot(mesh.data.vertices[i].normal) for i in ids)})
(root/'Docs/Animation/SurfaceSeams/boundaries.json').write_text(json.dumps(rows), encoding='utf-8')
print('BOUNDARIES_ANALYZED',len(rows),'ORIGINAL',original.name)
