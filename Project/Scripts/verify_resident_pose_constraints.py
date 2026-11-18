"""정면 시선, 손목 중립 각도, 어린이 양손의 상판 접촉 위치를 검사한다."""
import unreal,json,math
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
assets=json.loads((root/'Docs/Characters/NPCAnimation/assets.json').read_text(encoding='utf-8'))
report={'passed':True,'checks':0,'roles':{}}
def angle(a,b):
    dot=abs(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w)
    return math.degrees(2*math.acos(min(1,dot)))
for role in ['Blacksmith','Guard','Market','Innkeeper','Child']:
    mesh=unreal.load_asset(assets[role]['mesh']);reference=unreal.AnimPoseExtensions.get_reference_pose(mesh.skeleton)
    names=[assets[role]['idle']] if role=='Child' else [assets[role]['idle']]+['/Game/Characters/NPC/Ambient/'+role+'/Animations/A_'+role+'_'+motion for motion in ['Waving','Acknowledging']]
    row={'head_error_degrees':0,'wrist_error_degrees':0,'wave_wrist_error_degrees':0,'hand_support_error_cm':0}
    for index,path in enumerate(names):
        clip=unreal.load_asset(path)
        for sample in range(max(2,int(clip.sequence_length*20)+1)):
            time=min(clip.sequence_length,sample*.05)
            pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,time,unreal.AnimPoseEvaluationOptions())
            if index==0:
                head=unreal.AnimPoseExtensions.get_bone_pose(pose,'Head',unreal.AnimPoseSpaces.WORLD)
                baseline=unreal.AnimPoseExtensions.get_bone_pose(reference,'Head',unreal.AnimPoseSpaces.WORLD)
                row['head_error_degrees']=max(row['head_error_degrees'],angle(head.rotation,baseline.rotation));report['checks']+=1
            for side,sign in [('Left',1),('Right',-1)]:
                if role=='Child':
                    hip=unreal.AnimPoseExtensions.get_bone_pose(pose,'Hips',unreal.AnimPoseSpaces.WORLD).translation
                    hand=unreal.AnimPoseExtensions.get_bone_pose(pose,side+'Hand',unreal.AnimPoseSpaces.WORLD).translation
                    error=(hand-(hip+unreal.Vector(sign*28,-8,-6))).length()
                    row['hand_support_error_cm']=max(row['hand_support_error_cm'],error)
                else:
                    hand=unreal.AnimPoseExtensions.get_bone_pose(pose,side+'Hand',unreal.AnimPoseSpaces.LOCAL)
                    baseline=unreal.AnimPoseExtensions.get_bone_pose(reference,side+'Hand',unreal.AnimPoseSpaces.LOCAL)
                    field='wave_wrist_error_degrees' if 'Waving' in path and side=='Right' else 'wrist_error_degrees'
                    row[field]=max(row[field],angle(hand.rotation,baseline.rotation))
                report['checks']+=1
    row['passed']=row['head_error_degrees']<.1 and row['wrist_error_degrees']<.1 and row['wave_wrist_error_degrees']<35.1 and row['hand_support_error_cm']<.5
    report['passed'] &= row['passed'];report['roles'][role]=row
(root/'Docs/Characters/NPCAnimation/pose-constraints.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
assert report['passed'],report
print('RESIDENT_POSE_CONSTRAINTS_OK',report['checks'])
