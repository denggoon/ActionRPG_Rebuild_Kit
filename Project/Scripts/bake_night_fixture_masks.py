"""원본 형상을 유지하며 위치와 표면 색으로 유리·숯 전용 발광 마스크를 만든다."""
import bpy
import json
import numpy as np
import sys
from pathlib import Path
from mathutils import Vector

root = Path('D:/Portfolio/UnrealProjects/MMO')
source = root / 'Saved/NightFixtures'
output = root / 'Docs/Environment/NightFixtures/Masks'
output.mkdir(parents=True, exist_ok=True)
definitions = [
    {'key': 'StreetLamp', 'mesh': 'medieval_wooden_street_lamp_quad_5k_Import0002', 'centers': [[-.194, -.015, 1.05]], 'half': [.09,.10,.068], 'power': 600, 'radius': 500, 'emission': 2, 'color': [1,.18,.012]},
    {'key': 'GuardLamp', 'mesh': 'guard_post_remesh_35k_Import0006', 'centers': [[.341,-.697,.887]], 'half': [.075,.09,.065], 'power': 450, 'radius': 500, 'emission': 2, 'color': [1,.18,.012]},
    {'key': 'TavernLamp', 'mesh': 'medieval_tavern_remesh_70k_Import0003', 'centers': [[-.506,-.306,.405],[-.115,-.394,.423]], 'half': [.052,.055,.048], 'power': 400, 'radius': 480, 'emission': 2, 'color': [1,.18,.012]},
    {'key': 'Brazier', 'mesh': 'brazier_remesh_25k_Import0008', 'centers': [[0,0,.92]], 'half': [.63,.63,.48], 'power': 900, 'radius': 550, 'emission': .7, 'color': [1,.075,.006]},
]
window_samples = json.loads((source/'sample_positions.json').read_text())['blue-roof-house-3d_Import0001']
assert len(window_samples)==14 and all(s['hit'] for s in window_samples)
window_centers = [s['location_blender'] for s in window_samples]
definitions.append({'key':'HouseWindows','kind':'window','mesh':'blue-roof-house-3d_Import0001','centers':window_centers,'half':[.085,.085,.115],'power':0,'radius':0,'emission':1.1,'color':[1,.24,.025]})
report = []
validate_only = '--validate-only' in sys.argv
for definition in definitions:
    name = definition['mesh']
    bpy.ops.wm.open_mainfile(filepath=str(source / (name + '.blend')))
    obj = next(o for o in bpy.context.scene.objects if o.type == 'MESH')
    texture = bpy.data.images.load(str(source / (name + '_BaseColor.png')))
    width, height = texture.size
    colors = np.array(texture.pixels[:], dtype=np.float32).reshape(height,width,4)
    size = 2048
    mask = np.zeros((size,size), dtype=np.float32)
    mesh = obj.data
    mesh.calc_loop_triangles()
    uv_layer = mesh.uv_layers[0].data
    centers = np.array(definition['centers'])
    half = np.array(definition['half'])
    touched = 0
    pane_hits = np.zeros(len(centers), dtype=np.int64)
    for triangle in mesh.loop_triangles:
        points = np.array([obj.matrix_world @ mesh.vertices[i].co for i in triangle.vertices])
        if definition['key'] != 'Brazier' and not any(np.all(points.max(axis=0) >= c-half) and np.all(points.min(axis=0) <= c+half) for c in centers):
            continue
        uv = np.array([uv_layer[i].uv for i in triangle.loops]) * size
        low = np.maximum(np.floor(uv.min(axis=0)).astype(int),0)
        high = np.minimum(np.ceil(uv.max(axis=0)).astype(int),size-1)
        if np.any(high < low):
            continue
        denominator = (uv[1,1]-uv[2,1])*(uv[0,0]-uv[2,0])+(uv[2,0]-uv[1,0])*(uv[0,1]-uv[2,1])
        if abs(denominator) < 1e-7:
            continue
        xx, yy = np.meshgrid(np.arange(low[0],high[0]+1)+.5,np.arange(low[1],high[1]+1)+.5)
        a = ((uv[1,1]-uv[2,1])*(xx-uv[2,0])+(uv[2,0]-uv[1,0])*(yy-uv[2,1]))/denominator
        b = ((uv[2,1]-uv[0,1])*(xx-uv[2,0])+(uv[0,0]-uv[2,0])*(yy-uv[2,1]))/denominator
        c = 1-a-b
        inside = (a>=0)&(b>=0)&(c>=0)
        positions = a[...,None]*points[0]+b[...,None]*points[1]+c[...,None]*points[2]
        tx = np.clip((xx/size*width).astype(int),0,width-1)
        ty = np.clip((yy/size*height).astype(int),0,height-1)
        rgb = colors[ty,tx,:3]
        red, green, blue = rgb[...,0],rgb[...,1],rgb[...,2]
        if definition['key'] == 'Brazier':
            # 붉은 숯만 고르고 외부 철판의 주황색 반사는 제외한다.
            region = (np.linalg.norm(positions[...,:2],axis=-1)<.62) & (((positions[...,2]>.65)&(positions[...,2]<1.02)) | ((positions[...,2]>.14)&(positions[...,2]<.29)))
            signal = np.clip((red-.23)*4,0,1)*np.clip((.48-green/(red+.001))*5,0,1)*np.clip((.4-blue/(red+.001))*5,0,1)
        elif definition['key']=='HouseWindows':
            region = np.any(np.all(np.abs(positions[...,None,:]-centers)<=half,axis=-1),axis=-1)
            signal = np.clip((red-.48)*5,0,1)*np.clip((green-.29)*5,0,1)*np.clip((.72-blue/(red+.001))*5,0,1)
        else:
            region = np.any(np.all(np.abs(positions[...,None,:]-centers)<=half,axis=-1),axis=-1)
            # 유리의 흰 중심도 포함하고 어두운 철제 테두리만 밝기로 제외한다.
            signal = np.clip((red-.48)*4,0,1)*np.clip((green-.26)*5,0,1)
        value = signal*inside*region
        if definition.get('kind')=='window':
            for index, center in enumerate(centers):
                pane_hits[index] += np.count_nonzero((value>.05)&np.all(np.abs(positions-center)<=half,axis=-1))
        block = mask[low[1]:high[1]+1,low[0]:high[0]+1]
        np.maximum(block,value,out=block)
        if np.any(value>.01):
            touched += 1
    assert np.count_nonzero(mask>.05)>25, (name, '발광 부위가 비어 있습니다.')
    if definition.get('kind')=='window':
        assert np.all(pane_hits>10), ('발광이 빠진 유리창',pane_hits.tolist())
    if validate_only:
        report.append({'key':definition['key'],'pixels':int(np.count_nonzero(mask>.05)),'pane_pixels':pane_hits.tolist() if definition.get('kind')=='window' else []})
        continue
    image = bpy.data.images.new('fixture_mask',width=size,height=size,alpha=True)
    image.colorspace_settings.name = 'Non-Color'
    pixels = np.ones((size,size,4),dtype=np.float32)
    pixels[:,:,:3] = mask[:,:,None]
    image.pixels.foreach_set(pixels.ravel())
    image.filepath_raw = str(output / ('T_FixtureMask_' + definition['key'] + '.png'))
    image.file_format = 'PNG'
    image.save()
    nodes = obj.active_material.node_tree.nodes
    links = obj.active_material.node_tree.links
    emission = next(n for n in nodes if n.type=='EMISSION')
    tex = nodes.new('ShaderNodeTexImage')
    tex.image = image
    color = nodes.new('ShaderNodeMixRGB')
    color.blend_type = 'ADD'
    color.inputs[0].default_value = 1
    base = next(n for n in nodes if n.type=='TEX_IMAGE' and n!=tex)
    links.new(base.outputs['Color'],color.inputs[1])
    links.new(tex.outputs['Color'],color.inputs[2])
    links.new(color.outputs[0],emission.inputs['Color'])
    cameras = [o for o in bpy.context.scene.objects if o.type=='CAMERA']
    bpy.context.scene.camera = cameras[3 if definition['key']=='TavernLamp' else 0]
    bpy.context.scene.render.filepath = str(source / (definition['key']+'_mask_review.png'))
    bpy.ops.render.render(write_still=True)
    definition['pane_positions_cm'] = [[c[0]*100,-c[1]*100,c[2]*100] for c in definition['centers']]
    definition['light_positions_cm'] = [] if definition.get('kind')=='window' else definition['pane_positions_cm']
    definition['mask_pixels'] = int(np.count_nonzero(mask>.05))
    definition['mask_triangles'] = touched
    report.append(definition)
report_name = 'pane_coverage.json' if validate_only else 'fixtures.json'
(root/'Docs/Environment/NightFixtures'/report_name).write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
