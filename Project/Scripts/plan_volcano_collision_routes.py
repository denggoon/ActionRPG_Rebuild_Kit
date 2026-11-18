"""표면 여유 공간이 있는 연결 지점에서 화산 이동 검증 경로를 고른다."""
import json
from collections import deque
from pathlib import Path
root=Path('Docs/Porting/MainSet31/VolcanoCollision')
d=json.loads((root/'before.json').read_text())
def farthest(graph,start):
 q=deque([start]);prev={start:None}
 while q:
  p=q.popleft()
  for v in graph[p]:
   if v not in prev:prev[v]=p;q.append(v)
 return p,prev
routes=[]
types=['volcano_wide_stone_bridge','volcano_stone_arch_bridge','ground_slab_01','ground_slab_02','ground_slab_03','flat_stone_01','flat_stone_02','caldera_rim_rock_01']
for pattern in types:
 step=75 if 'bridge' in pattern else 200
 rows=[r for r in d['samples'] if not r['complex'] and pattern in r['mesh'] and r['point'][0]%step==0 and r['point'][1]%step==0]
 pts={(r['point'][0],r['point'][1]):r for r in rows};graph={k:[] for k in pts}
 for k,r in pts.items():
  for dx,dy in [(step,0),(-step,0),(0,step),(0,-step)]:
   n=(k[0]+dx,k[1]+dy)
   if n in pts and abs(pts[n]['point'][2]-r['point'][2])<=32:graph[k].append(n)
 seen=set();groups=[]
 for k in graph:
  if k in seen:continue
  _,pr=farthest(graph,k);seen.update(pr);groups.append(pr)
 if not groups:continue
 group=max(groups,key=len);start,_=farthest(graph,next(iter(group)));end,pr=farthest(graph,start);path=[];k=end
 while k is not None:path.append(k);k=pr[k]
 path.reverse()
 # 연결된 통로의 끝까지 실제 이동하도록 경로를 보존한다.
 if len(path)>=3:routes.append({'name':pattern,'points':[pts[k]['point'] for k in path],'floor_actors':sorted({pts[k]['floor'] for k in path})})
(root/'routes.json').write_text(json.dumps({'routes':routes,'meshes':json.loads((root/'policy.json').read_text())['meshes']},ensure_ascii=False,indent=2),encoding='utf-8');print([(r['name'],len(r['points']),r['floor_actors'][:2]) for r in routes])
