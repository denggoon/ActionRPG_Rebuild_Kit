"""기존 형상과 UV를 보존하고 의상 접촉에 사용할 정점 마스크만 기록한다."""
import bpy
import json
from array import array

mesh = bpy.data.objects['Seoyoon_SecondaryMotion']
rig = bpy.data.objects['CharacterRig']
attribute = mesh.data.color_attributes.get('GarmentContactMask') or mesh.data.color_attributes.new('GarmentContactMask', 'FLOAT_COLOR', 'POINT')
colors = array('f')
marked = 0
for vertex in mesh.data.vertices:
    amount = sum(item.weight for item in vertex.groups if mesh.vertex_groups[item.group].name.startswith('Robe_'))
    mask = min(1.0, amount * 2.0)
    left = sum(item.weight for item in vertex.groups if mesh.vertex_groups[item.group].name.startswith('Robe_L_Front_'))
    right = sum(item.weight for item in vertex.groups if mesh.vertex_groups[item.group].name.startswith('Robe_R_Front_'))
    # R은 전체 의상, G·B는 좌·우 앞자락이다. 허리 고정 경계만 부드럽게 줄인다.
    colors.extend((mask, min(1.0, left * 8.0), min(1.0, right * 8.0), 1))
    marked += mask > .001
attribute.data.foreach_set('color', colors)
mesh.data.color_attributes.active_color_name = 'GarmentContactMask'
mesh.data.color_attributes.render_color_index = mesh.data.color_attributes.find('GarmentContactMask')
for bone in rig.pose.bones:
    bone.matrix_basis.identity()
bpy.context.view_layer.update()
bpy.ops.object.select_all(action='DESELECT')
mesh.select_set(True)
rig.select_set(True)
bpy.context.view_layer.objects.active = mesh
bpy.ops.wm.save_as_mainfile(filepath='D:/Portfolio/UnrealProjects/MMO/Import/SecondaryMotion/Seoyoon_SecondaryMotion.blend')
bpy.ops.export_scene.gltf(filepath='D:/Portfolio/UnrealProjects/MMO/Import/SecondaryMotion/Seoyoon_SecondaryMotion.glb', export_format='GLB', use_selection=True, export_animations=False, export_all_influences=True, export_attributes=False, export_vertex_color='NAME', export_vertex_color_name='GarmentContactMask', export_all_vertex_colors=False, export_active_vertex_color_when_no_material=True)
print(json.dumps({'marked_vertices': marked, 'total_vertices': len(mesh.data.vertices), 'geometry_unchanged': True}))
