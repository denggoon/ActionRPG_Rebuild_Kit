"""공중 공격을 원본에서 다시 베이크하고 목·머리 보정량의 전후 차이를 검증한다."""
import json
import math
import runpy
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
folder='/Game/Characters/Seoyoon/Combat'
source=unreal.load_asset(folder+'/Retargeted/A_Seoyoon_AirSlam')

def inspect():
    report={}
    for name,start,end in [('Raise',10,22),('Strike',42,74),('Hold',74,74)]:
        clip=unreal.load_asset(folder+'/Animations/A_Seoyoon_AirSlam'+name)
        differences={'neck':[],'Head':[]}
        # 30fps 원본과 60fps 베이크의 중간 보간 오차를 피하고 실제 저장 키를 비교한다.
        frames=unreal.AnimationLibrary.get_num_frames(clip)
        for index in range(frames+1):
            fraction=index/frames
            original=unreal.AnimPoseExtensions.get_anim_pose_at_time(source,(start+(end-start)*fraction)/30,unreal.AnimPoseEvaluationOptions())
            corrected=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.sequence_length*fraction,unreal.AnimPoseEvaluationOptions())
            for bone in differences:
                a,b=[unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.LOCAL).rotation for pose in [original,corrected]]
                dot=abs(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w)
                differences[bone].append(math.degrees(2*math.acos(min(1,dot))))
        report[name]={bone:max(values) for bone,values in differences.items()}
    return report

before=inspect()
previous=root/'Docs/Combat/air-neck-verification.json'
if previous.exists():
    before=json.loads(previous.read_text(encoding='utf-8'))['before_max_local_correction_degrees']
runpy.run_path(str(root/'Scripts/apply_air_attack.py'))
after=inspect()
report={'before_max_local_correction_degrees':before,'after_max_local_correction_degrees':after,
        'passed':all(item['neck']<=10.2 and item['Head']<=15.2 for item in after.values())}
(root/'Docs/Combat/air-neck-verification.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('AIR_NECK_CHECK',report)
assert report['passed']
