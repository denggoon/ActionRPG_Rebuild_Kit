"""FBX 골격의 루트에 단위 배율이 남지 않도록 센티미터로 내보낸다."""
import bpy
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation/MixamoReference.glb'))
reference=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
rotations={b.name:(reference.matrix_world@b.matrix_local).to_quaternion().to_matrix().to_4x4() for b in reference.data.bones}
for name in ['Blacksmith','Guard','Market','Innkeeper','Child']:
    bpy.ops.wm.open_mainfile(filepath=str(root/'Import/NPCAnimation'/f'{name}-rigged.blend'))
    mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH')
    arm=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
    for vertex in mesh.data.vertices: vertex.co*=100
    bpy.context.view_layer.objects.active=arm
    bpy.ops.object.mode_set(mode='EDIT')
    positions={b.name:b.head.copy()*100 for b in arm.data.edit_bones}
    for bone in arm.data.edit_bones:
        length=bone.length*100
        if bone.name in rotations:
            matrix=rotations[bone.name].copy();matrix.translation=positions[bone.name];bone.matrix=matrix;bone.length=length
        else:
            bone.head*=100;bone.tail*=100
    bpy.ops.object.mode_set(mode='OBJECT')
    bpy.context.scene.unit_settings.system='METRIC'; bpy.context.scene.unit_settings.scale_length=.01
    bpy.ops.object.select_all(action='DESELECT');mesh.select_set(True);arm.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(root/'Import/NPCAnimation'/f'SK_{name}_Resident.fbx'),use_selection=True,object_types={'MESH','ARMATURE'},add_leaf_bones=False,bake_anim=False,axis_forward='-Y',axis_up='Z',apply_unit_scale=True,path_mode='STRIP')
print('NPC_CENTIMETER_EXPORT_OK')
