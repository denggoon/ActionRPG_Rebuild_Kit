"""보조 리깅을 위한 원본 모델 구조를 확인한다."""
import bpy
import json

bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.gltf(filepath="D:/Portfolio/UnrealProjects/MMO/Import/UnityTestLevel/Seoyoon_RunLoop.glb")
for obj in bpy.context.scene.objects:
    if obj.type == "ARMATURE":
        obj.data.pose_position = "REST"
        print("리그", obj.name, "행렬", [list(row) for row in obj.matrix_world])
        print(json.dumps([{ "name": bone.name, "head": list(bone.head_local), "tail": list(bone.tail_local), "parent": bone.parent.name if bone.parent else None} for bone in obj.data.bones]))
    elif obj.type == "MESH":
        print("메시", obj.name, "정점", len(obj.data.vertices), "크기", list(obj.dimensions), "행렬", [list(row) for row in obj.matrix_world])
        print("정점 그룹", [group.name for group in obj.vertex_groups])
bpy.ops.wm.save_as_mainfile(filepath="D:/Portfolio/UnrealProjects/MMO/Import/SecondaryMotion/Seoyoon_Source.blend")
