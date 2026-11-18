import unreal,json
from pathlib import Path
folder='/Game/Characters/Seoyoon/Guard'
rows=[]
for sub,prefix in [('Source','A_Mixamo_'),('Retargeted','A_Seoyoon_'),('Animations','A_Seoyoon_')]:
 for name in ['BlockingIdle','Walk','Kick']:
  clip=unreal.load_asset(folder+'/'+sub+'/'+prefix+'Guard'+name)
  opts=unreal.AnimPoseEvaluationOptions()
  p=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,.5,opts)
  row={'asset':clip.get_path_name(),'bones':{}}
  for bone in ['Hips','Spine','Spine02','LeftHand','RightHand','LeftFoot','RightFoot','Head']:
   t=unreal.AnimPoseExtensions.get_bone_pose(p,bone,unreal.AnimPoseSpaces.WORLD)
   row['bones'][bone]=[round(t.translation.x,2),round(t.translation.y,2),round(t.translation.z,2)]
  rows.append(row)
Path(unreal.Paths.project_dir()+'Saved/guard_pose_inspection.json').write_text(json.dumps(rows,indent=2),encoding='utf-8')
