"""현재 레벨의 인체 메시와 주변 의자의 배치·골격을 읽는다."""
import json
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve()
rows=[]; seats=[]
for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    for mesh in actor.get_components_by_class(unreal.SkeletalMeshComponent):
        asset=mesh.get_editor_property('skeletal_mesh_asset')
        if not asset: continue
        skeleton=asset.get_editor_property('skeleton')
        pose=unreal.AnimPoseExtensions.get_reference_pose(skeleton)
        names=list(map(str,unreal.AnimPoseExtensions.get_bone_names(pose)))
        rows.append({'actor':actor.get_path_name(),'label':actor.get_actor_label(),'class':actor.get_class().get_path_name(),'mesh':asset.get_path_name(),'skeleton':skeleton.get_path_name(),'bones':names,'location':list(actor.get_actor_location().to_tuple()),'rotation':list(actor.get_actor_rotation().to_tuple()),'scale':list(actor.get_actor_scale3d().to_tuple()),'mesh_scale':list(mesh.get_editor_property('relative_scale3d').to_tuple()),'animation_class':str(mesh.get_editor_property('anim_class'))})
    if any(word in actor.get_actor_label().lower() for word in ['chair','bench','stool','seat']):
        bounds=actor.get_actor_bounds(False)
        seats.append({'actor':actor.get_path_name(),'label':actor.get_actor_label(),'location':list(actor.get_actor_location().to_tuple()),'rotation':list(actor.get_actor_rotation().to_tuple()),'bounds_center':list(bounds[0].to_tuple()),'bounds_extent':list(bounds[1].to_tuple())})
output=root/'Docs/Characters/NPCAnimation'; output.mkdir(parents=True,exist_ok=True)
(output/'before.json').write_text(json.dumps({'characters':rows,'seats':seats},ensure_ascii=False,indent=2),encoding='utf-8')
print('NPC_INVENTORY',json.dumps([{k:v for k,v in row.items() if k!='bones'} for row in rows],ensure_ascii=False))
print('SEATS',json.dumps(seats,ensure_ascii=False))
