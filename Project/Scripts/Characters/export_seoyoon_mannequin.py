"""Blender에서 파츠별 기준 자세, 표면 법선과 재질 색을 내보낸다."""
import json
from pathlib import Path

import bpy

project = Path(__file__).resolve().parents[2]
graph = bpy.context.evaluated_depsgraph_get()
parts = []
for collection in bpy.context.scene.collection.children:
    if not collection.name.startswith(('01', '02', '03', '04', '05')):
        continue
    for part in collection.objects:
        for modifier in part.modifiers:
            if modifier.type == 'SUBSURF':
                modifier.levels = min(modifier.levels, 1)
        bpy.context.view_layer.update()
        mesh = part.evaluated_get(graph).data
        mesh.calc_loop_triangles()
        parts.append({
            'name': part.name,
            'color': list(mesh.materials[0].diffuse_color)[:3],
            'vertices': [
                [round(float(value), 5) for value in (*[coordinate * 100 for coordinate in v.co], *v.normal)]
                for v in mesh.vertices
            ],
            'triangles': [list(t.vertices) for t in mesh.loop_triangles],
        })
assert len(parts) == 56
destination = project / 'Scripts/Characters/SeoyoonMannequinParts.json'
destination.write_text(json.dumps(parts, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
