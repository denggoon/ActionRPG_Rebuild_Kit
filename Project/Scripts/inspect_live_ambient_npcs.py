import unreal
for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    if isinstance(actor,unreal.AmbientNpcActor):
        print('LIVE_NPC',actor.get_name(),actor.get_actor_label(),actor.get_actor_location(),actor.get_editor_property('_mesh').skeletal_mesh_asset.get_path_name(),[str(t) for t in actor.tags])
