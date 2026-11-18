"""저장된 ABP 연결, 골격 호환, 반복 경계와 제자리 처리를 검증한다."""
import json
import math
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
folder = '/Game/Characters/Seoyoon/Locomotion'
bp = unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
mesh = unreal.get_default_object(bp.generated_class()).mesh
report = {'mesh': mesh.get_editor_property('skeletal_mesh_asset').get_path_name(),
          'anim_class': mesh.get_editor_property('anim_class').get_path_name(),
          'animation_mode': str(mesh.get_editor_property('animation_mode')), 'clips': {}}
for name in ['Idle', 'Walk', 'Run', 'JumpStart', 'Fall', 'Landing']:
    clip = unreal.load_asset(folder + '/Animations/A_Seoyoon_' + name)
    poses = [unreal.AnimPoseExtensions.get_anim_pose_at_time(clip, t, unreal.AnimPoseEvaluationOptions())
             for t in [0.0, clip.sequence_length]]
    names = unreal.AnimPoseExtensions.get_bone_names(poses[0])
    maximum = 0.0
    for bone in names:
        a, b = [unreal.AnimPoseExtensions.get_bone_pose(pose, bone).rotation for pose in poses]
        dot = abs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w)
        maximum = max(maximum, math.degrees(2 * math.acos(min(1.0, dot))))
    root_positions = [unreal.AnimPoseExtensions.get_bone_pose(pose, 'Hips').translation for pose in poses]
    report['clips'][name] = {'length': clip.sequence_length, 'rate': clip.get_editor_property('rate_scale'),
                              'loop_rotation_difference_deg': maximum,
                              'root_xy': [[p.x, p.y] for p in root_positions],
                              'root_motion': clip.get_editor_property('enable_root_motion'),
                              'skeleton_matches': clip.get_editor_property('skeleton') == mesh.get_editor_property('skeletal_mesh_asset').skeleton}
report['passed'] = 'ABP_SeoyoonLocomotion_C' in report['anim_class'] and all(
    x['skeleton_matches'] and not x['root_motion'] and all(abs(v) < 0.001 for p in x['root_xy'] for v in p)
    for x in report['clips'].values()) and all(report['clips'][x]['loop_rotation_difference_deg'] < 1 for x in ['Idle', 'Walk', 'Run', 'Fall'])
(root / 'Docs/Porting/SeoyoonLocomotion/asset-verification.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('SEOYOON_ASSET_CHECK', report)
assert report['passed']
