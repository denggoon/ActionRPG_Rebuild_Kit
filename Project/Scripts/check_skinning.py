import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
pawn = unreal.GameplayStatics.get_player_character(world, 0)
pawn.set_actor_location(unreal.Vector(0, 0, 500), False, False)
pawn.get_editor_property("character_movement").set_movement_mode(unreal.MovementMode.MOVE_NONE)
pawn.mesh.set_animation(None)
print("위치", pawn.get_actor_location(), "본", pawn.mesh.get_socket_location("Hips"))
