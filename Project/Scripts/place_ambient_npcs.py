"""기존 NPC의 위치·크기를 유지하고 어린이를 기존 의자에 앉힌다."""
import unreal,json,shutil
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
unreal.EditorLoadingAndSavingUtils.load_map('/Game/Levels/MainSet14_MMO')
backup=root/'Saved/NpcAnimationBackup/MainSet14_MMO.umap';backup.parent.mkdir(parents=True,exist_ok=True)
if not backup.exists(): shutil.copy2(root/'Content/Levels/MainSet14_MMO.umap',backup)
assets=json.loads((root/'Docs/Characters/NPCAnimation/assets.json').read_text(encoding='utf-8'))
sources=json.loads((root/'Docs/Characters/NPCAnimation/sources.json').read_text(encoding='utf-8'))
subsystem=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
actors=list(subsystem.get_all_level_actors()); by_name={actor.get_name():actor for actor in actors}
chair=by_name['StaticMeshActor_181']
report=[]
for role,definition in sources.items():
    for row in definition['actors']:
        original=by_name[row['name']]
        if 'AmbientNpcSource' not in [str(tag) for tag in original.tags]: original.tags=list(original.tags)+['AmbientNpcSource']
        original.set_actor_hidden_in_game(True); original.set_is_temporarily_hidden_in_editor(True);original.set_actor_enable_collision(False)
        original.set_editor_property('is_editor_only_actor',True)
        if original.get_actor_location().length()<1: continue
        label=row['label']+'_Animated'
        actor=next((item for item in actors if item.get_actor_label()==label),None)
        if not actor: actor=subsystem.spawn_actor_from_class(unreal.AmbientNpcActor,original.get_actor_location(),original.get_actor_rotation())
        actor.set_actor_label(label);actor.set_actor_transform(original.get_actor_transform(),False,True)
        actor.tags=['AmbientNpc',role,'Source_'+row['name']]
        actor.set_editor_property('_seated',role=='Child')
        mesh=actor.get_editor_property('_mesh');mesh.set_skeletal_mesh_asset(unreal.load_asset(assets[role]['mesh']))
        mesh.set_animation_mode(unreal.AnimationMode.ANIMATION_BLUEPRINT)
        blueprint=unreal.load_asset(assets[role]['blueprint']);assert blueprint.get_editor_property('target_skeleton')==mesh.skeletal_mesh_asset.skeleton
        mesh.set_anim_instance_class(blueprint.generated_class())
        actor.set_editor_property('_greetings',[unreal.load_asset(path) for path in assets[role]['greetings']])
        if role=='Child':
            idle=unreal.load_asset(assets[role]['idle'])
            pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(idle,idle.sequence_length*.5,unreal.AnimPoseEvaluationOptions())
            hip=unreal.AnimPoseExtensions.get_bone_pose(pose,'Hips',unreal.AnimPoseSpaces.WORLD).translation
            scale=actor.get_actor_scale3d(); seat=chair.get_actor_location()+unreal.Vector(0,0,149*chair.get_actor_scale3d().z)
            position=seat+unreal.Vector(0,0,8-hip.z*scale.z)
            rotation=chair.get_actor_rotation()
            position+=unreal.MathLibrary.get_right_vector(rotation)*56
            actor.set_actor_location_and_rotation(position,rotation,False,True)
            actor.get_editor_property('_body').set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        report.append({'role':role,'actor':actor.get_path_name(),'label':label,'source':original.get_path_name(),'location':list(actor.get_actor_location().to_tuple()),'rotation':list(actor.get_actor_rotation().to_tuple()),'scale':list(actor.get_actor_scale3d().to_tuple()),'mesh':mesh.skeletal_mesh_asset.get_path_name(),'abp':mesh.anim_class.get_path_name()})
# 원점에 남은 가져오기용 모델은 보관하되 플레이용 NPC와 겹쳐 표시하지 않는다.
for actor in actors:
    if actor.get_actor_location().length()>1: continue
    components=actor.get_components_by_class(unreal.MeshComponent)
    if any('/chr_child/' in str(getattr(component,'static_mesh',None)) for component in components) or isinstance(actor,unreal.SkeletalMeshActor):
        actor.set_editor_property('is_editor_only_actor',True);actor.set_actor_hidden_in_game(True);actor.set_actor_enable_collision(False);actor.set_is_temporarily_hidden_in_editor(True)
assert len([row for row in report if row['role']=='Child'])==1
assert len(report)==12,len(report)
assert unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True,True)
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
assert unreal.EditorLoadingAndSavingUtils.save_map(world,'/Game/Levels/MainSet14_MMO')
(root/'Docs/Characters/NPCAnimation/placement.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('AMBIENT_NPC_PLACEMENT_OK',len(report))
