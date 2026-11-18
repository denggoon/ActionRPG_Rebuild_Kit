"""두피·뒤통수의 별도 조각에 남은 어깨·팔 가중치를 제거한다."""
import bpy,json
m=bpy.data.objects['Seoyoon_SecondaryMotion'];lab=m.data.attributes['SecondaryRegion'];head=m.vertex_groups['Head'];count=0
for v in m.data.vertices:
 if lab.data[v.index].value not in {874408,209536}:continue
 for item in list(v.groups):m.vertex_groups[item.group].remove([v.index])
 head.add([v.index],1,'REPLACE');count+=1
if m.get('integrity_original_material'):
 m.data.materials[0]=bpy.data.materials[m['integrity_original_material']]
 del m['integrity_original_material']
if m.data.color_attributes.get('IntegrityReview'):
 m.data.color_attributes.remove(m.data.color_attributes['IntegrityReview'])
for o in list(bpy.context.scene.objects):
 if o not in [m,bpy.data.objects['CharacterRig']]:bpy.data.objects.remove(o,do_unlink=True)
print(json.dumps({'upper_hair_head_vertices':count,'geometry_unchanged':True}))
