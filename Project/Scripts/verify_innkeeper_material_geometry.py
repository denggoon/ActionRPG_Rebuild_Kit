"""엔진에서 내보낸 수정 전후 모델의 형상·UV·골격과 가중치를 비교한다."""
import json,struct,hashlib
from pathlib import Path
import numpy as np
root=Path('D:/Portfolio/UnrealProjects/MMO');work=root/'Import/InnkeeperTextureRepair';out=root/'Docs/Characters/NPCAnimation/HairRepair'
def read(path):
 b=path.read_bytes();n=struct.unpack_from('<I',b,12)[0];doc=json.loads(b[20:20+n]);offset=20+n;size=struct.unpack_from('<I',b,offset)[0];return doc,b[offset+8:offset+8+size]
def access(doc,raw,index):
 a=doc['accessors'][index];v=doc['bufferViews'][a['bufferView']];dt={5126:'<f4',5125:'<u4',5123:'<u2',5121:'u1'}[a['componentType']];count={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}[a['type']]
 return np.frombuffer(raw,dtype=dt,count=a['count']*count,offset=v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(a['count'],count)
a,ar=read(work/'Before.glb');b,br=read(work/'After.glb');ap=a['meshes'][0]['primitives'][0];bp=b['meshes'][0]['primitives'][0];results={}
for key in ['POSITION','NORMAL','TEXCOORD_0','TEXCOORD_1','JOINTS_0','WEIGHTS_0']:
 if key not in ap['attributes'] or key not in bp['attributes']:continue
 x=access(a,ar,ap['attributes'][key]);y=access(b,br,bp['attributes'][key]);same=x.shape==y.shape and np.allclose(x,y,atol=1e-6,rtol=0)
 results[key]={'passed':bool(same),'before_shape':list(x.shape),'after_shape':list(y.shape),'max_error':float(np.max(np.abs(x.astype(float)-y))) if x.shape==y.shape else None}
x=access(a,ar,ap['indices']);y=access(b,br,bp['indices']);results['indices']={'passed':bool(np.array_equal(x,y))}
results['skeleton']={'passed':a.get('skins')==b.get('skins') and [(n.get('name'),n.get('translation'),n.get('rotation'),n.get('scale'),n.get('children')) for n in a['nodes']]==[(n.get('name'),n.get('translation'),n.get('rotation'),n.get('scale'),n.get('children')) for n in b['nodes']]}
color_doc,color_raw=read(work/'AfterWithMask.glb');color_primitive=color_doc['meshes'][0]['primitives'][0]
assert 'COLOR_0' in color_primitive['attributes'],'저장된 엔진 메시의 정점 마스크가 없습니다.'
c=access(color_doc,color_raw,color_primitive['attributes']['COLOR_0']);results['color_mask']={'passed':bool(np.max(c[:,0])>0 and np.min(c[:,0])==0 and np.max(c[:,1])>0),'components':c.shape[1],'red_nonzero':int(np.count_nonzero(c[:,0])),'green_nonzero':int(np.count_nonzero(c[:,1]))}
report={'passed':all(v['passed'] for v in results.values()),'checks':results}
(out/'engine-geometry-verification.json').write_text(json.dumps(report,indent=2),encoding='utf-8');print(json.dumps(report,indent=2))
