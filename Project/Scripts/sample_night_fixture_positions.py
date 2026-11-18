"""조사 화면의 유리 표면을 역투영해 모델 기준 광원 위치를 얻는다."""
import bpy
import json
from pathlib import Path
from mathutils import Vector

out = Path('D:/Portfolio/UnrealProjects/MMO/Saved/NightFixtures')
sources = json.loads((out / 'source_views.json').read_text())
samples = {
    'blue-roof-house-3d_Import0001': [(0,185,674),(0,292,597),(0,444,320),(0,657,668),(1,416,327),(1,395,420),(1,520,417),(1,350,697),(1,510,719),(2,170,696),(2,492,634),(2,615,706),(3,384,314),(3,294,695)],
    'medieval_wooden_street_lamp_quad_5k_Import0002': [(0, 327, 365)],
    'guard_post_remesh_35k_Import0006': [(0, 528, 465)],
    'medieval_tavern_remesh_70k_Import0003': [(0, 210, 501), (3, 516, 513), (3, 548, 483)],
    'brazier_remesh_25k_Import0008': [(0, 315, 528)],
}
results = {}
for name, clicks in samples.items():
    bpy.ops.wm.open_mainfile(filepath=str(out / (name + '.blend')))
    cameras = [o for o in bpy.context.scene.objects if o.type == 'CAMERA']
    values = []
    for index, x, y in clicks:
        camera = cameras[index]
        scale = camera.data.ortho_scale
        origin = camera.matrix_world @ Vector(((x / 800 - .5) * scale, (.5 - y / 800) * scale, 0))
        direction = camera.matrix_world.to_quaternion() @ Vector((0,0,-1))
        hit, location, normal, face, obj, matrix = bpy.context.scene.ray_cast(bpy.context.evaluated_depsgraph_get(), origin, direction)
        values.append({'click': [index,x,y], 'hit': hit, 'location_blender': list(location), 'unreal_cm': [location.x*100, -location.y*100, location.z*100]})
    results[name] = values
(out / 'sample_positions.json').write_text(json.dumps(results, indent=2))
