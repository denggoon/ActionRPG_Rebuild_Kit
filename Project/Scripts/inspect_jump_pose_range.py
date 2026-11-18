"""고관절·무릎·발목 사이의 각도로 공중 자세를 비교한다."""
import unreal
import math
import json
from pathlib import Path
clip = unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Retargeted/A_Seoyoon_Jump')
rows = []
for index in range(12, 33):
    time = index / 30
    pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(clip, time, unreal.AnimPoseEvaluationOptions())
    row = {'time': time}
    for side in ['Right', 'Left']:
        points = [unreal.AnimPoseExtensions.get_bone_pose(pose, side + name, unreal.AnimPoseSpaces.WORLD).translation for name in ['UpLeg', 'Leg', 'Foot']]
        first, second = points[0] - points[1], points[2] - points[1]
        dot = first.x * second.x + first.y * second.y + first.z * second.z
        row[side] = {'angle': math.degrees(math.acos(max(-1, min(1, dot / first.length() / second.length())))), 'knee': [points[1].x, points[1].y, points[1].z], 'foot': [points[2].x, points[2].y, points[2].z]}
    rows.append(row)
path = Path(unreal.Paths.project_dir()) / 'Docs/SecondaryMotion/PoseSurface/jump-range.json'
path.write_text(json.dumps(rows, ensure_ascii=False, indent=2), encoding='utf-8')
unreal.log('JUMP_POSE_RANGE_EXPORTED')
