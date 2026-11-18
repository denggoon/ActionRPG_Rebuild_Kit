"""최종 GLB와 수정 전 GLB의 뒷머리·보조 본 가중치를 비교한다."""
import json
import struct
from pathlib import Path
import numpy as np

root=Path(__file__).resolve().parents[1]
def load(path):
    raw=path.read_bytes(); offset=12
    while offset<len(raw):
        size,kind=struct.unpack_from('<II',raw,offset); data=raw[offset+8:offset+8+size]; offset+=8+size
        if kind==0x4E4F534A: doc=json.loads(data)
        elif kind==0x004E4942: binary=data
    def read(index):
        a=doc['accessors'][index]; view=doc['bufferViews'][a['bufferView']]
        dtype={5121:'u1',5123:'<u2',5125:'<u4',5126:'<f4'}[a['componentType']]
        width={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}[a['type']]
        item=np.dtype(dtype).itemsize
        result=np.ndarray((a['count'],width),dtype=dtype,buffer=binary,offset=view.get('byteOffset',0)+a.get('byteOffset',0),strides=(view.get('byteStride',item*width),item)).copy()
        if a.get('normalized') and a['componentType']!=5126: result=result.astype(float)/np.iinfo(result.dtype).max
        return result
    node=next(n for n in doc['nodes'] if 'mesh' in n and 'skin' in n)
    names=[doc['nodes'][i]['name'] for i in doc['skins'][node['skin']]['joints']]
    attrs=doc['meshes'][node['mesh']]['primitives'][0]['attributes']
    positions=read(attrs['POSITION']); weights=np.zeros((len(positions),len(names)),dtype=np.float32)
    for slot in range(8):
        if 'JOINTS_'+str(slot) not in attrs: break
        joints=read(attrs['JOINTS_'+str(slot)]); values=read(attrs['WEIGHTS_'+str(slot)])
        for column in range(4): np.add.at(weights,(np.arange(len(joints)),joints[:,column]),values[:,column])
    return positions,weights,names

old,old_weights,old_names=load(root/'Saved/SurfaceSeamBackup/Import/SecondaryMotion/Seoyoon_SecondaryMotion.glb')
new,new_weights,new_names=load(root/'Import/SecondaryMotion/Seoyoon_SecondaryMotion.glb')
assert old.shape==new.shape
assert set(old_names)==set(new_names)
new_weights=new_weights[:,[new_names.index(name) for name in old_names]]
hair=[i for i,name in enumerate(old_names) if name.startswith('Hair_')]
secondary=[i for i,name in enumerate(old_names) if name.startswith(('Hair_','Robe_'))]
head=old_names.index('Head')
hair_mask=old_weights[:,hair].sum(axis=1)>1.e-5
back_mask=(old[:,2]<=-.015)&(old[:,1]>=1.28)&(old_weights[:,head]>.9)
report={'same_vertex_count':len(old),'maximum_position_difference_m':float(np.max(np.abs(old-new))),
        'hair_secondary_vertices':int(hair_mask.sum()),'back_head_vertices':int(back_mask.sum()),
        'hair_max_weight_difference':float(np.max(np.abs(old_weights[hair_mask]-new_weights[hair_mask]))),
        'back_head_max_weight_difference':float(np.max(np.abs(old_weights[back_mask]-new_weights[back_mask])))}
report['passed']=report['maximum_position_difference_m']<1.e-6 and report['hair_max_weight_difference']<1.e-4 and report['back_head_max_weight_difference']<1.e-4
(root/'Docs/Animation/SurfaceSeams/exported-hair-preservation.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print(report)
assert report['passed']
