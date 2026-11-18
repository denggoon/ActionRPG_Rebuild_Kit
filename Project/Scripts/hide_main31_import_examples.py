"""배경에 남은 플레이어 임포트 견본을 런타임에서 제외한다."""
import unreal
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.load_level('/Game/Levels/MainSet31_MMO')
count = 0
for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    if isinstance(actor, unreal.SkeletalMeshActor) and actor.get_actor_label() in {'서윤_Import2', 'Meshy_SkeletalMesh_서윤_Import0001'}:
        actor.set_editor_property('is_editor_only_actor', True)
        actor.set_actor_hidden_in_game(True)
        actor.set_actor_enable_collision(False)
        count += 1
assert level.save_current_level()
print('MAIN31_IMPORT_EXAMPLES_HIDDEN', count)
