import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir())
rows={}
for key,path in [('source','/Game/Characters/Seoyoon/Guard/Source/A_Mixamo_GuardBlockingIdle'),('target','/Game/Characters/Seoyoon/Guard/Animations/A_Seoyoon_GuardBlockingIdle')]:
 clip=unreal.load_asset(path)
 mesh=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Source/SK_MixamoFemale') if key=='source' else unreal.load_asset(json.loads((root/'Docs/Porting/SeoyoonLocomotion/baseline.json').read_text(encoding='utf-8'))['mesh'])
 poses={'reference':unreal.AnimPoseExtensions.get_reference_pose(mesh.skeleton),'guard':unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,.5,unreal.AnimPoseEvaluationOptions())}
 rows[key]={}
 for kind,pose in poses.items():
  rows[key][kind]={}
  for side in ['Left','Right']:
   for suffix in ['ForeArm','Hand','HandThumb1','HandThumb2','HandThumb3','HandIndex1','HandIndex2','HandIndex3','HandMiddle1','HandMiddle2','HandMiddle3','HandRing1','HandRing2','HandRing3','HandPinky1','HandPinky2','HandPinky3']:
    bone=side+suffix
    row={}
    for space in [unreal.AnimPoseSpaces.LOCAL,unreal.AnimPoseSpaces.WORLD]:
     t=unreal.AnimPoseExtensions.get_bone_pose(pose,bone,space)
     row[str(space)]={'position':[t.translation.x,t.translation.y,t.translation.z],'rotation':[t.rotation.x,t.rotation.y,t.rotation.z,t.rotation.w]}
    rows[key][kind][bone]=row
(root/'Saved/guard_hand_inspection.json').write_text(json.dumps(rows,indent=2),encoding='utf-8')
print('GUARD_HAND_INSPECTION_OK')
