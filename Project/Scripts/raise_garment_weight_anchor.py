"""앞자락의 고정 경계를 허리로 올려 허벅지 움직임을 수용한다. 형상·UV는 유지한다."""
import bpy,json
m=bpy.data.objects['Seoyoon_SecondaryMotion']
names={g.index:g.name for g in m.vertex_groups}
hips=m.vertex_groups['Hips'].index
changed=0
for v in m.data.vertices:
 old={x.group:x.weight for x in v.groups if x.weight>.000001}
 front=sum(w for g,w in old.items() if names[g].startswith('Robe_') and '_Front_' in names[g])
 robe=sum(w for g,w in old.items() if names[g].startswith('Robe_'))
 if robe<.0001 or front/robe<.85 or not (.775<v.co.z<.94): continue
 t=max(0,min(1,(.94-v.co.z)/.10)); amount=t*t*(3-2*t)
 weights={g:w/robe*amount for g,w in old.items() if names[g].startswith('Robe_')}
 weights[hips]=1-amount
 for g in list(old): m.vertex_groups[g].remove([v.index])
 for g,w in weights.items():
  if w>.000001: m.vertex_groups[g].add([v.index],w,'REPLACE')
 changed+=1
print(json.dumps({'waist_transition_vertices':changed,'geometry_unchanged':True}))
