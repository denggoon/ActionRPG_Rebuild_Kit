"""얼굴 표식의 방향이 원본 애니메이션과 일치하는지 여러 모션에서 확인한다."""
import json
import math
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
folder = '/Game/Characters/Seoyoon/Locomotion'
report = {'motions': {}, 'passed': True}
definitions = [('Idle', 'Idle', 0.0, 8.333333), ('Walking', 'Walking', 0.0, 0.9666666), ('Running', 'Running', 0.0, 0.6999999), ('Jump', 'Jump', 0.0, 2.0)]
for name, target_name, start, end in definitions:
    source = unreal.load_asset(folder + '/Source/A_Mixamo_' + name)
    target = unreal.load_asset(folder + '/Retargeted/A_Seoyoon_' + target_name)
    rows = []
    for fraction in [0.0, 0.25, 0.5, 0.75, 0.9999]:
        original = unreal.AnimPoseExtensions.get_anim_pose_at_time(source, start + (end - start) * fraction, unreal.AnimPoseEvaluationOptions())
        result = unreal.AnimPoseExtensions.get_anim_pose_at_time(target, target.sequence_length * fraction, unreal.AnimPoseEvaluationOptions())
        src_head = unreal.AnimPoseExtensions.get_bone_pose(original, 'Head', unreal.AnimPoseSpaces.WORLD)
        dst_head = unreal.AnimPoseExtensions.get_bone_pose(result, 'Head', unreal.AnimPoseSpaces.WORLD)
        dst_front = unreal.AnimPoseExtensions.get_bone_pose(result, 'headfront', unreal.AnimPoseSpaces.WORLD)
        a = src_head.rotation.rotate_vector(unreal.Vector(0, 0, 1))
        b = dst_front.translation - dst_head.translation
        pitch = lambda v: math.degrees(math.atan2(v.z, math.hypot(v.x, v.y)))
        rows.append({'fraction': fraction, 'source_pitch': pitch(a), 'target_pitch': pitch(b), 'error': pitch(b) - pitch(a)})
    report['motions'][target_name] = rows
    report['passed'] &= all(abs(row['error']) < 2 for row in rows)
(root / 'Docs/Porting/SeoyoonLocomotion/head-retarget-alignment.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('SEOYOON_HEAD_CHECK', report)
assert report['passed']

