"""원본과 리타깃 결과의 머리 기준축과 얼굴 방향을 비교한다."""
import json
import math
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
folder = '/Game/Characters/Seoyoon/Locomotion'
report = {}
def vec(value):
    return [value.x, value.y, value.z]
for label, path, neck in [('source', folder + '/Source/A_Mixamo_Idle', 'Neck'),
                          ('target', folder + '/Animations/A_Seoyoon_Idle', 'neck')]:
    clip = unreal.load_asset(path)
    reference = unreal.AnimPoseExtensions.get_reference_pose(clip.get_editor_property('skeleton'))
    items = []
    for time in [None, 0.0, 2.0, 4.0, 6.0]:
        pose = reference if time is None else unreal.AnimPoseExtensions.get_anim_pose_at_time(clip, time, unreal.AnimPoseEvaluationOptions())
        item = {'time': time}
        for bone in [neck, 'Head', 'headfront', 'head_end', 'HeadTop_End']:
            if bone not in [str(x) for x in unreal.AnimPoseExtensions.get_bone_names(pose)]:
                continue
            transform = unreal.AnimPoseExtensions.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.WORLD)
            item[bone] = {'translation': vec(transform.translation), 'rotation': str(transform.rotation),
                          'x': vec(transform.rotation.rotate_vector(unreal.Vector(1, 0, 0))),
                          'y': vec(transform.rotation.rotate_vector(unreal.Vector(0, 1, 0))),
                          'z': vec(transform.rotation.rotate_vector(unreal.Vector(0, 0, 1)))}
        items.append(item)
    report[label] = items
retargeter = unreal.load_asset(folder + '/RTG_MixamoToSeoyoon')
controller = unreal.IKRetargeterController.get_controller(retargeter)
report['pose_offsets'] = {bone: str(controller.get_rotation_offset_for_retarget_pose_bone(bone, unreal.RetargetSourceOrTarget.TARGET)) for bone in ['neck', 'Head', 'Spine']}
(root / 'Docs/Porting/SeoyoonLocomotion/head-before.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('SEOYOON_HEAD_INSPECT_OK', report)
