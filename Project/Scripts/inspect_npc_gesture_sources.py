"""원본 앉기와 고개 인사의 관절 움직임 및 몽타주 속도를 비교한다."""
import unreal,json,math
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
sources=json.loads((root/'Docs/Characters/NPCAnimation/exact-sources.json').read_text(encoding='utf-8'))
report={}
for name in ['Sitting','Acknowledging','Waving']:
    clip=unreal.load_asset(sources[name]['clip']);samples=[]
    for i in range(61):
        pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.sequence_length*i/60,unreal.AnimPoseEvaluationOptions())
        row={'time':clip.sequence_length*i/60}
        for side in ['Left','Right']:
            knee=unreal.AnimPoseExtensions.get_bone_pose(pose,side+'Leg',unreal.AnimPoseSpaces.WORLD).translation
            ankle=unreal.AnimPoseExtensions.get_bone_pose(pose,side+'Foot',unreal.AnimPoseSpaces.WORLD).translation
            direction=ankle-knee;row[side+'_shin_angle']=math.degrees(math.atan2(direction.y,-direction.z))
        row['head_quat']=list(unreal.AnimPoseExtensions.get_bone_pose(pose,'Head',unreal.AnimPoseSpaces.WORLD).rotation.to_tuple())
        samples.append(row)
    report[name]={'length':clip.sequence_length,'samples':samples}
    assert unreal.GLTFExporter.export_to_gltf(clip,str(root/'Import/NPCAnimation'/('Source_'+name+'.glb')),unreal.GLTFExportOptions(),set())
(root/'Docs/Characters/NPCAnimation/gesture-source-samples.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('NPC_GESTURE_SOURCE_INSPECTION_OK')
