"""도구 분리 전후 저장된 모든 본의 자세와 클립 설정이 유지되는지 확인한다."""
import json
import math
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve()
output=root/'Docs/Porting/SeoyoonLocomotion'
path=output/'editor-refactor-baseline.json'
current={}
for name in ['Idle','Walk','Run','JumpStart','Fall','Landing']:
    clip=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_'+name)
    rows=[]
    for fraction in [0,0.25,0.5,0.75,1]:
        pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.sequence_length*fraction,unreal.AnimPoseEvaluationOptions())
        bones={}
        for bone in unreal.AnimPoseExtensions.get_bone_names(pose):
            t=unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.LOCAL)
            bones[str(bone)]={'position':[t.translation.x,t.translation.y,t.translation.z], 'rotation':[t.rotation.x,t.rotation.y,t.rotation.z,t.rotation.w],'scale':[t.scale3d.x,t.scale3d.y,t.scale3d.z]}
        rows.append(bones)
    current[name]={'length':clip.sequence_length,'rate':clip.get_editor_property('rate_scale'),'samples':rows}
if '-CaptureRefactorBaseline' in unreal.SystemLibrary.get_command_line():
    path.write_text(json.dumps(current,ensure_ascii=False),encoding='utf-8')
else:
    baseline=json.loads(path.read_text(encoding='utf-8'))
    report={'motions':{},'passed':True}
    for name,data in current.items():
        previous=baseline[name]
        position_error=scale_error=rotation_error=0.0
        for before,after in zip(previous['samples'],data['samples']):
            assert before.keys()==after.keys()
            for bone,value in after.items():
                old=before[bone]
                position_error=max(position_error,math.dist(value['position'],old['position']))
                scale_error=max(scale_error,math.dist(value['scale'],old['scale']))
                dot=abs(sum(a*b for a,b in zip(value['rotation'],old['rotation'])))
                rotation_error=max(rotation_error,math.degrees(2*math.acos(min(1,dot))))
        passed=position_error<0.001 and scale_error<0.001 and rotation_error<0.05 and abs(previous['length']-data['length'])<0.0001 and previous['rate']==data['rate']
        report['motions'][name]={'position_error_cm':position_error,'rotation_error_deg':rotation_error,'scale_error':scale_error,'passed':passed}
        report['passed'] &= passed
    (output/'editor-refactor-verification.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    assert report['passed'], report
print('EDITOR_REFACTOR_CHECK_OK')
