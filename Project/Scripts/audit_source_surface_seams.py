"""원본 GLB에서 같은 위치의 정점 가중치 차이를 읽기 전용으로 조사한다."""
import json,struct
from pathlib import Path
import numpy as np
root=Path(__file__).resolve().parents[1]
raw=(root/'Import/SecondaryMotion/Seoyoon_SecondaryMotion.glb').read_bytes()
offset=12
while offset<len(raw):
    size,kind=struct.unpack_from('<II',raw,offset); data=raw[offset+8:offset+8+size]; offset+=8+size
    if kind==0x4E4F534A: doc=json.loads(data)
    elif kind==0x004E4942: binary=data

def read(index):
    a=doc['accessors'][index]; v=doc['bufferViews'][a['bufferView']]
    dtype={5121:'u1',5123:'<u2',5125:'<u4',5126:'<f4'}[a['componentType']]
    width={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}[a['type']]
    item=np.dtype(dtype).itemsize
    out=np.ndarray((a['count'],width),dtype=dtype,buffer=binary,offset=v.get('byteOffset',0)+a.get('byteOffset',0),strides=(v.get('byteStride',item*width),item)).copy()
    if a.get('normalized') and a['componentType']!=5126: out=out.astype(float)/np.iinfo(out.dtype).max
    return out
rows=[]
for node in doc['nodes']:
    if 'mesh' not in node or 'skin' not in node: continue
    names=[doc['nodes'][i].get('name',str(i)) for i in doc['skins'][node['skin']]['joints']]
    for p in doc['meshes'][node['mesh']]['primitives']:
        attrs=p['attributes']; positions=read(attrs['POSITION']); weights=np.zeros((len(positions),len(names)),dtype=np.float32)
        for i in range(8):
            if 'JOINTS_'+str(i) not in attrs: break
            js=read(attrs['JOINTS_'+str(i)]); ws=read(attrs['WEIGHTS_'+str(i)])
            for column in range(4): np.add.at(weights,(np.arange(len(js)),js[:,column]),ws[:,column])
        quantized=np.round(positions,5)
        _,inverse,counts=np.unique(quantized,axis=0,return_inverse=True,return_counts=True)
        order=np.argsort(inverse); starts=np.r_[0,np.cumsum(counts)]
        examples=[]; mismatches=0; regional={'neck':0,'waist':0,'other':0}
        for group in np.where(counts>1)[0]:
            ids=order[starts[group]:starts[group+1]]
            difference=float(np.max(np.sum(np.abs(weights[ids]-weights[ids[0]]),axis=1)))
            if difference<0.01: continue
            mismatches+=1
            height=float(positions[ids[0],1])
            area='neck' if 1.3<height<1.5 else 'waist' if .8<height<1.05 else 'other'
            regional[area]+=1
            if area!='other' and len([x for x in examples if x['area']==area])<5:
                examples.append({'area':area,'position_m':positions[ids[0]].tolist(),'weight_L1_difference':difference,'weights':[{names[j]:round(float(weights[v,j]),4) for j in np.where(weights[v]>.001)[0]} for v in ids[:4]]})
        rows.append({'node':node.get('name'),'vertices':len(positions),'bounds_m':[positions.min(0).tolist(),positions.max(0).tolist()],'coincident_weight_mismatch_groups':mismatches,'regions':regional,'examples':examples})
output=root/'Docs/Animation/SurfaceSeams'; output.mkdir(parents=True,exist_ok=True)
(output/'source-weight-audit.json').write_text(json.dumps({'source':'Import/SecondaryMotion/Seoyoon_SecondaryMotion.glb','note':'같은 위치의 독립 표면일 수도 있어 수치는 실제 틈의 개수가 아니다. 현재 Unreal LOD와의 대응 및 자세별 변형 검사가 필요하다.','primitives':rows},ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(rows,ensure_ascii=False,indent=2))
