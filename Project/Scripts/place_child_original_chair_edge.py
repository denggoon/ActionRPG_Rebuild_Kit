"""처음 어린이가 서 있던 쪽의 의자 끝으로 옮겨 바깥을 향해 앉힌다."""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
chair=next(a for a in actors if a.get_name()=='StaticMeshActor_181')
original=next(a for a in actors if a.get_name()=='StaticMeshActor_100')
child=next(a for a in actors if isinstance(a,unreal.AmbientNpcActor) and a.actor_has_tag('Child'))
data=json.loads((root/'Docs/Characters/NPCAnimation/assets.json').read_text(encoding='utf-8'))
clip=unreal.load_asset(data['Child']['idle'])
pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.sequence_length*.5,unreal.AnimPoseEvaluationOptions())
hip=unreal.AnimPoseExtensions.get_bone_pose(pose,'Hips',unreal.AnimPoseSpaces.WORLD).translation
rotation=chair.get_actor_rotation();front=unreal.MathLibrary.get_right_vector(rotation)
assert (original.get_actor_location()-chair.get_actor_location()).dot(front)>0,'원래 배치 방향 확인 필요'
seat=chair.get_actor_location()+unreal.Vector(0,0,149*chair.get_actor_scale3d().z)
position=seat+unreal.Vector(0,0,8-hip.z*child.get_actor_scale3d().z)+front*56
child.set_actor_location_and_rotation(position,rotation,False,True)
child.modify()
assert unreal.EditorLoadingAndSavingUtils.save_map(world,'/Game/Levels/MainSet14_MMO')
path=root/'Docs/Characters/NPCAnimation/corrected-poses.json'
report=json.loads(path.read_text(encoding='utf-8'))
report['child_placement']={'location':list(position.to_tuple()),'rotation':list(rotation.to_tuple()),'edge_offset_cm':56,'original_skirt_length':True,'thigh_down_degrees':55,'originally_placed_side':True}
path.write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('CHILD_ORIGINAL_CHAIR_EDGE_OK',position,rotation)
