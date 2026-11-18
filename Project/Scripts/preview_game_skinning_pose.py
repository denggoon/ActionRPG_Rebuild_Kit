"""언리얼 클립의 실제 변형을 Blender 기준 자세에 적용해 형상을 비교한다."""
import bpy
import json
import numpy as np
from pathlib import Path
from mathutils import Matrix, Quaternion, Vector

root = Path('D:/Portfolio/UnrealProjects/MMO')
poses = json.loads((root / 'Docs/SecondaryMotion/PoseSurface/game-poses.json').read_text(encoding='utf-8'))
rig = bpy.data.objects['CharacterRig']
mesh = bpy.data.objects['Seoyoon_SecondaryMotion']
names = ['Hips', 'Spine', 'Head', 'RightHand', 'LeftHand', 'RightFoot', 'LeftFoot']
source = np.array([poses['idle'][name]['ref']['p'] + [1] for name in names])
target = np.array([list(rig.data.bones[name].head_local) for name in names])
fit = np.linalg.lstsq(source, target, rcond=None)[0]
conversion = Matrix(np.vstack([fit.T, [0, 0, 0, 1]]).tolist())
error = float(np.max(np.abs(source @ fit - target)))
assert error < .0001, error

def matrix(transform):
    q = transform['q']
    return Matrix.LocRotScale(Vector(transform['p']), Quaternion((q[3], q[0], q[1], q[2])), Vector(transform['s']))

def apply_pose(name):
    rig.data.pose_position = 'POSE'
    for bone in rig.pose.bones:
        bone.matrix_basis.identity()
    bpy.context.view_layer.update()
    for bone in rig.pose.bones:
        item = poses[name].get(bone.name)
        if item:
            deformation = conversion @ matrix(item['pose']) @ matrix(item['ref']).inverted() @ conversion.inverted()
            bone.matrix = deformation @ bone.bone.matrix_local
            bpy.context.view_layer.update()

apply_pose('raise')
print(json.dumps({'reference_alignment_error_m': error, 'conversion': [list(row) for row in conversion]}))
