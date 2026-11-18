"""Blender에서 원본 골격과 스킨 웨이트를 유지하며 키트용 메시를 내보낸다."""
import sys
from pathlib import Path

import bpy

source, destination, ratio = sys.argv[sys.argv.index('--') + 1:]
if Path(source).suffix == '.blend':
    bpy.ops.wm.open_mainfile(filepath=source)
else:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=source)

bpy.ops.object.select_all(action='DESELECT')
rigs = set()
for mesh in list(bpy.context.scene.objects):
    if mesh.type != 'MESH' or not (rig := mesh.find_armature()):
        continue
    rigs.add(rig)
    bpy.context.view_layer.objects.active = mesh
    mesh.select_set(True)
    modifier = mesh.modifiers.new('RebuildKitDecimate', 'DECIMATE')
    modifier.ratio = float(ratio)
    bpy.ops.object.modifier_move_to_index(modifier=modifier.name, index=0)
    bpy.ops.object.modifier_apply(modifier=modifier.name)

assert rigs, '스킨이 연결된 메시가 없습니다.'
for rig in rigs:
    if Path(source).suffix == '.blend':
        rig.name = 'Armature'
    rig.animation_data_clear()
    rig.select_set(True)
    for bone in rig.pose.bones:
        bone.matrix_basis.identity()

bpy.ops.export_scene.fbx(filepath=destination, use_selection=True, object_types={'ARMATURE', 'MESH'},
                         bake_anim=False, add_leaf_bones=False, use_armature_deform_only=False, mesh_smooth_type='FACE')
