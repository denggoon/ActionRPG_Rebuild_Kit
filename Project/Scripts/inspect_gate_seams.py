import bpy, bmesh, json
from pathlib import Path
bpy.ops.wm.open_mainfile(filepath='D:/Portfolio/UnrealProjects/MMO/SourceArt/Environment/Gates/GateSeparated.blend')
obj = bpy.data.objects['SM_GateFrame']
bm = bmesh.new()
bm.from_mesh(obj.data)
edges = set(e for e in bm.edges if e.is_boundary)
groups = []
while edges:
    edge = edges.pop()
    pending = [edge]
    group = [edge]
    while pending:
        current = pending.pop()
        for vertex in current.verts:
            for neighbor in vertex.link_edges:
                if neighbor in edges:
                    edges.remove(neighbor)
                    pending.append(neighbor)
                    group.append(neighbor)
    verts = set(v for e in group for v in e.verts)
    points = [obj.matrix_world @ v.co for v in verts]
    groups.append({'edges':len(group),'min':[min(p[k] for p in points) for k in range(3)],'max':[max(p[k] for p in points) for k in range(3)]})
Path('D:/Portfolio/UnrealProjects/MMO/Saved/GateSeams.json').write_text(json.dumps(groups,indent=2))
print(json.dumps(groups))
