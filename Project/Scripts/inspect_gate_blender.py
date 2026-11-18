import bpy, json
from pathlib import Path

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath='D:/Portfolio/UnrealProjects/MMO/Saved/GateOriginal.fbx')
rows = []
for obj in bpy.data.objects:
    if obj.type != 'MESH':
        continue
    mesh = obj.data
    neighbors = [set() for v in mesh.vertices]
    for edge in mesh.edges:
        a,b = edge.vertices
        neighbors[a].add(b)
        neighbors[b].add(a)
    seen = set()
    for vertex in mesh.vertices:
        if vertex.index in seen:
            continue
        pending = [vertex.index]
        ids = []
        seen.add(vertex.index)
        while pending:
            i = pending.pop()
            ids.append(i)
            for j in neighbors[i]:
                if j not in seen:
                    seen.add(j)
                    pending.append(j)
        points = [obj.matrix_world @ mesh.vertices[i].co for i in ids]
        rows.append({'count': len(ids), 'min': [min(p[k] for p in points) for k in range(3)], 'max': [max(p[k] for p in points) for k in range(3)]})
Path('D:/Portfolio/UnrealProjects/MMO/Saved/GateGeometry.json').write_text(json.dumps(rows,indent=2))
bpy.ops.wm.save_as_mainfile(filepath='D:/Portfolio/UnrealProjects/MMO/Saved/GateOriginal.blend')
print('GATE_COMPONENTS', len(rows), 'VERTICES', sum(r['count'] for r in rows))
