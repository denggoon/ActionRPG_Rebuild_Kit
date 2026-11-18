"""두피부터 어깨 위까지 형태를 고정하고 어깨 아래에서 보조 움직임을 연결한다."""
import bpy,json
m=bpy.data.objects['Seoyoon_SecondaryMotion']; names={g.index:g.name for g in m.vertex_groups}
head=m.vertex_groups['Head'].index; count=0
for v in m.data.vertices:
 old={g.group:g.weight for g in v.groups if g.weight>.000001}
 hair={g:w for g,w in old.items() if names[g].startswith('Hair_')}
 total=sum(hair.values())
 if total<=.000001:continue
 t=max(0,min(1,(1.24-v.co.z)/.16)); amount=t*t*(3-2*t)
 weights={g:w/total*amount for g,w in hair.items()}
 weights[head]=1-amount
 for g in old:m.vertex_groups[g].remove([v.index])
 for g,w in weights.items():
  if w>.000001:m.vertex_groups[g].add([v.index],w,'REPLACE')
 count+=1
print(json.dumps({'hair_transition_vertices':count,'rigid_above_m':1.24,'geometry_unchanged':True}))
