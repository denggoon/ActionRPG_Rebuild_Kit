"""여섯 재생 클립의 목 기울기와 시선 범위를 저장 후 검사한다."""
import json
import math
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve()
folder='/Game/Characters/Seoyoon/Locomotion'
report={'motions':{},'passed':True}
for name in ['Idle','Walk','Run','JumpStart','Fall','Landing']:
    clip=unreal.load_asset(folder+'/Animations/A_Seoyoon_'+name)
    rows=[]
    for index in range(61):
        time=clip.sequence_length*index/60
        pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,time,unreal.AnimPoseEvaluationOptions())
        bone=lambda name:unreal.AnimPoseExtensions.get_bone_pose(pose,name,unreal.AnimPoseSpaces.WORLD)
        head,neck,front=bone('Head'),bone('neck'),bone('headfront')
        face=front.translation-head.translation
        axis=head.translation-neck.translation
        pitch=math.degrees(math.atan2(face.z,math.hypot(face.x,face.y)))
        tilt=math.degrees(math.atan2(math.hypot(axis.x,axis.y),axis.z))
        rows.append({'time':time,'gaze_pitch_deg':pitch,'neck_tilt_deg':tilt})
    item={'gaze_min_deg':min(x['gaze_pitch_deg'] for x in rows),'gaze_max_deg':max(x['gaze_pitch_deg'] for x in rows),'neck_max_deg':max(x['neck_tilt_deg'] for x in rows),'samples':rows}
    item['passed']=item['gaze_min_deg']>=-5.2 and item['gaze_max_deg']<=8.2 and item['neck_max_deg']<=5.2
    report['motions'][name]=item
    report['passed'] &= item['passed']
(root/'Docs/Porting/SeoyoonLocomotion/posture-verification.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('SEOYOON_POSTURE_CHECK',report['passed'])
assert report['passed']
