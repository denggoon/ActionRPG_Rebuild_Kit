"""원본에서 연결된 경계의 가중치를 복구하고 같은 자세로 변형을 비교한다."""
import bpy
import json
import numpy as np
from pathlib import Path
from collections import Counter
from mathutils import Matrix, Quaternion, Vector

root = Path('D:/Portfolio/UnrealProjects/MMO')
mesh = bpy.data.objects['Seoyoon_SecondaryMotion']
rig = bpy.data.objects['CharacterRig']
with bpy.data.libraries.load(str(root/'Import/SecondaryMotion/Seoyoon_Source.blend'), link=False) as (source, target):
    target.objects = source.objects
original = next(obj for obj in target.objects if obj and obj.type == 'MESH' and len(obj.data.vertices) == len(mesh.data.vertices))
names = [group.name for group in mesh.vertex_groups]
positions = np.empty((len(mesh.data.vertices), 3), dtype=np.float32)
mesh.data.vertices.foreach_get('co', positions.ravel())
original_positions = np.empty_like(positions)
original.data.vertices.foreach_get('co', original_positions.ravel())
assert float(np.max(np.linalg.norm(positions-original_positions, axis=1))) < 0.051
before = [{mesh.vertex_groups[item.group].name: item.weight for item in vertex.groups if item.weight > 1.e-6} for vertex in mesh.data.vertices]
protected_back_hair = np.array([point[1] >= .015 and point[2] >= 1.28 and before[index].get('Head',0) > .9 for index,point in enumerate(positions)])
source_weights = [{original.vertex_groups[item.group].name: item.weight for item in vertex.groups if item.weight > 1.e-6} for vertex in original.data.vertices]
groups = {}
for index, point in enumerate(positions):
    groups.setdefault(tuple(np.rint(point*100000).astype(int)), []).append(index)
hair_regions = {575864, 273920}
robe_regions = {26536,2256,974656,470136,313720,915088,799888,804064,53816,766120,462184}
labels = mesh.data.attributes['SecondaryRegion']
secondary_regions = set(hair_regions | robe_regions)
for index, weights in enumerate(before):
    if any(name.startswith(('Hair_', 'Robe_')) for name in weights):
        secondary_regions.add(labels.data[index].value)
# 허리 갑옷의 본체에는 자락 끝의 극소량 가중치가 남아 있으나 인체 표면이다.
secondary_regions.difference_update({353216, 515184})
secondary_regions.add(209536)

def limited(values, limit=8):
    pairs = sorted(values.items(), key=lambda item: (-item[1],item[0]))[:limit]
    total = sum(value for _,value in pairs)
    return {name:value/total for name,value in pairs if value/total > 1.e-6}

after = []
restored = 0
for index, point in enumerate(positions):
    current = before[index]
    region = labels.data[index].value
    if region in secondary_regions or protected_back_hair[index]:
        after.append(limited(current,4))
        continue
    weights = dict(source_weights[index])
    after.append(limited(weights))
    restored += 1

# 원본 자동 가중치의 네 번째 본이 바뀌는 작은 면도 완만하게 연결한다.
# UV 중복 정점은 먼저 같은 점으로 묶고, 실제 연결된 변만 이웃으로 사용한다.
triangles=np.array([polygon.vertices[:] for polygon in mesh.data.polygons],dtype=np.int32)
eligible=np.array([labels.data[i].value not in secondary_regions and not protected_back_hair[i] and 1.26<point[2]<1.47 for i,point in enumerate(positions)])
ids=np.flatnonzero(eligible)
points,inverse=np.unique(np.rint(positions[ids]*100000).astype(np.int64),axis=0,return_inverse=True)
lookup=np.full(len(before),-1,dtype=np.int32); lookup[ids]=inverse
body_edges=np.vstack([triangles[:,[0,1]],triangles[:,[1,2]],triangles[:,[2,0]]])
body_edges=body_edges[np.all(eligible[body_edges],axis=1)]
body_edges=np.unique(np.sort(lookup[body_edges],axis=1),axis=0)
body_edges=body_edges[body_edges[:,0]!=body_edges[:,1]]
body_names=sorted(set(name for i in ids for name in after[i]))
name_lookup={name:i for i,name in enumerate(body_names)}
field=np.zeros((len(points),len(body_names)),dtype=np.float32)
counts=np.bincount(inverse,minlength=len(points)).astype(np.float32)
for row,index in enumerate(ids):
    for name,value in after[index].items(): field[inverse[row],name_lookup[name]]+=value
field/=counts[:,None]
neighbors=np.r_[body_edges,body_edges[:,::-1]]
degree=np.bincount(neighbors[:,0],minlength=len(points)).astype(np.float32)
fade=np.minimum(np.clip((points[:,2]/100000-1.26)/.04,0,1),np.clip((1.47-points[:,2]/100000)/.02,0,1))*.75
for iteration in range(64):
    total=np.zeros_like(field)
    np.add.at(total,neighbors[:,0],field[neighbors[:,1]])
    average=total/np.maximum(degree[:,None],1)
    blend=fade*(degree>0)
    field=field*(1-blend[:,None])+average*blend[:,None]
for row,index in enumerate(ids):
    after[index]=limited({name:float(field[inverse[row],column]) for column,name in enumerate(body_names) if field[inverse[row],column]>1.e-6})
for index,point in enumerate(positions):
    if labels.data[index].value in secondary_regions or protected_back_hair[index] or point[2]<=1.32:
        continue
    # 턱까지 머리에 고정하고 목 아래에서부터 연속적인 높이 함수로 연결한다.
    amount=float(np.clip((point[2]-1.32)/.08,0,1))
    amount=amount*amount*(3-2*amount)
    weights={name:value*(1-amount) for name,value in after[index].items()}
    weights['Head']=weights.get('Head',0)+amount
    after[index]=limited(weights)
for index,point in enumerate(positions):
    if labels.data[index].value in secondary_regions:
        continue
    # 뒤통수의 머리는 그대로 고정하고 앞쪽 목까지는 넓은 범위에서 연속적으로 줄인다.
    rear=float(np.clip((point[1]+.06)/.075,0,1))
    height=float(np.clip((point[2]-1.23)/.05,0,1))
    amount=rear*rear*(3-2*rear)*height*height*(3-2*height)
    if amount<=0:
        continue
    weights={name:value*(1-amount) for name,value in after[index].items()}
    weights['Head']=weights.get('Head',0)+amount
    after[index]=limited(weights)

unified = 0
seam_pairs = []
for ids in groups.values():
    if len(ids)<2:
        continue
    # 옷자락·머리카락과 인체가 우연히 겹친 위치는 서로 붙이지 않는다.
    ids = [i for i in ids if labels.data[i].value not in secondary_regions]
    if len(ids)<2:
        continue
    # 원본에서 같은 가중치였던 표면만 경계 복구 대상으로 삼는다.
    weights = source_weights[ids[0]]
    if any(max([abs(weights.get(name,0)-source_weights[i].get(name,0)) for name in set(weights)|set(source_weights[i])] or [0]) > 1.e-5 for i in ids):
        continue
    representative = next((i for i in ids if protected_back_hair[i]), ids[0])
    canonical = after[representative]
    for i in ids:
        unified += after[i] != canonical
        after[i] = dict(canonical)
        if .8 < positions[i,2] < 1.52:
            seam_pairs.append((ids[0],i))

changed = [i for i in range(len(before)) if max([abs(before[i].get(name,0)-after[i].get(name,0)) for name in set(before[i])|set(after[i])] or [0]) > 1.e-5]
# 경계와 수정된 면 전체를 검사한다. 작은 변만 제외하고 긴 면의 늘어짐도 측정한다.
assert all(len(p.vertices)==3 for p in mesh.data.polygons)
changed_mask = np.zeros(len(before),dtype=bool); changed_mask[changed]=True
selected = triangles[np.any(changed_mask[triangles],axis=1)]
edges = np.vstack([selected[:,[0,1]],selected[:,[1,2]],selected[:,[2,0]]])
rest_lengths=np.linalg.norm(positions[edges[:,0]]-positions[edges[:,1]],axis=1)
edges=edges[rest_lengths>.001]; rest_lengths=rest_lengths[rest_lengths>.001]
pairs=np.asarray(seam_pairs,dtype=np.int32)
used=np.unique(np.r_[edges.ravel(),pairs.ravel()])
remap=np.full(len(before),-1,dtype=np.int32); remap[used]=np.arange(len(used))
edges=remap[edges]; pairs=remap[pairs]
poses=json.loads((root/'Docs/Animation/SurfaceSeams/game-poses.json').read_text(encoding='utf-8'))
first=next(iter(poses.values()))['bones']
landmarks=['Hips','Spine','Head','RightHand','LeftHand','RightFoot','LeftFoot']
x=np.array([first[name]['ref']['p']+[1] for name in landmarks])
y=np.array([list(rig.data.bones[name].head_local) for name in landmarks])
fit=np.linalg.lstsq(x,y,rcond=None)[0]
conversion=Matrix(np.vstack([fit.T,[0,0,0,1]]).tolist())
alignment=float(np.max(np.abs(x@fit-y)))
assert alignment < .0001
bone_names=sorted(set(name for i in used for name in set(before[i])|set(after[i])))
def dense(data):
    result=np.zeros((len(used),len(bone_names)),dtype=np.float32)
    lookup={name:i for i,name in enumerate(bone_names)}
    for row,i in enumerate(used):
        for name,value in data[i].items(): result[row,lookup[name]]=value
    return result
old_weights,new_weights=dense(before),dense(after)
homogeneous=np.c_[positions[used],np.ones(len(used),dtype=np.float32)]
def matrix(value):
    q=value['q']
    return Matrix.LocRotScale(Vector(value['p']),Quaternion((q[3],q[0],q[1],q[2])),Vector(value['s']))
rows=[]
worst=[]
for label,record in poses.items():
    old=np.zeros((len(used),3),dtype=np.float32); new=np.zeros_like(old)
    for column,name in enumerate(bone_names):
        item=record['bones'].get(name)
        transform=conversion@matrix(item['pose'])@matrix(item['ref']).inverted()@conversion.inverted() if item else Matrix.Identity(4)
        delta=homogeneous@np.array(transform,dtype=np.float32).T[:,:3]
        old+=delta*old_weights[:,column,None]; new+=delta*new_weights[:,column,None]
    rows.append({'pose':label,
        'before_gap_cm':float(np.max(np.linalg.norm(old[pairs[:,0]]-old[pairs[:,1]],axis=1)))*160,
        'after_gap_cm':float(np.max(np.linalg.norm(new[pairs[:,0]]-new[pairs[:,1]],axis=1)))*160,
        'before_edge_stretch':float(np.max(np.linalg.norm(old[edges[:,0]]-old[edges[:,1]],axis=1)/rest_lengths)),
        'after_edge_stretch':float(np.max(np.linalg.norm(new[edges[:,0]]-new[edges[:,1]],axis=1)/rest_lengths))})
    ratio=np.linalg.norm(new[edges[:,0]]-new[edges[:,1]],axis=1)/rest_lengths
    if float(np.max(ratio))>2:
        edge_index=int(np.argmax(ratio))
        ids=used[edges[edge_index]]
        worst.append({'pose':label,'ratio':float(ratio[edge_index]),'ids':ids.tolist(),'positions':positions[ids].tolist(),'regions':[labels.data[int(i)].value for i in ids],'before':[before[i] for i in ids],'after':[after[i] for i in ids],'original':[source_weights[i] for i in ids]})
for i in changed:
    vertex=mesh.data.vertices[i]
    for item in list(vertex.groups): mesh.vertex_groups[item.group].remove([i])
    for name,weight in after[i].items(): mesh.vertex_groups[name].add([i],weight,'REPLACE')
for bone in rig.pose.bones: bone.matrix_basis.identity()
bpy.context.view_layer.update()
report={'changed_vertices':len(changed),'original_weight_candidates':restored,'unified_vertices':unified,'tested_poses':len(rows),'reference_alignment_error_m':alignment,'geometry_unchanged':True,'uv_unchanged':True,'max_before_gap_cm':max(row['before_gap_cm'] for row in rows),'max_after_gap_cm':max(row['after_gap_cm'] for row in rows),'max_before_edge_stretch':max(row['before_edge_stretch'] for row in rows),'max_after_edge_stretch':max(row['after_edge_stretch'] for row in rows),'poses':rows}
report['protected_back_hair_vertices']=int(np.count_nonzero(protected_back_hair))
report['back_hair_weights_unchanged']=all(max([abs(before[i].get(name,0)-after[i].get(name,0)) for name in set(before[i])|set(after[i])] or [0])<1.e-5 for i in np.flatnonzero(protected_back_hair))
(root/'Docs/Animation/SurfaceSeams/repair-metrics.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
(root/'Docs/Animation/SurfaceSeams/worst-edges.json').write_text(json.dumps(worst,indent=2),encoding='utf-8')
assert report['max_after_gap_cm']<.02,report
assert report['back_hair_weights_unchanged'], '뒷머리 고정 영역이 수정됨'
assert report['max_after_edge_stretch']<report['max_before_edge_stretch'], '수정 후 면 늘어짐이 증가함'
assert report['max_after_edge_stretch']<10, '작은 면의 과도한 늘어짐이 남음'
bpy.ops.object.select_all(action='DESELECT')
mesh.select_set(True); rig.select_set(True); bpy.context.view_layer.objects.active=mesh
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Import/SecondaryMotion/Seoyoon_SecondaryMotion.blend'))
bpy.ops.export_scene.gltf(filepath=str(root/'Import/SecondaryMotion/Seoyoon_SecondaryMotion.glb'),export_format='GLB',use_selection=True,export_animations=False,export_all_influences=True,export_attributes=False,export_vertex_color='NAME',export_vertex_color_name='GarmentContactMask',export_all_vertex_colors=False,export_active_vertex_color_when_no_material=True)
print('SURFACE_BOUNDARIES_REPAIRED',json.dumps({key:value for key,value in report.items() if key!='poses'}))
