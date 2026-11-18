import unreal
mesh = unreal.load_asset("/Game/Ported/TestLevel/Seoyoon/Seoyoon/SkeletalMeshes/Seoyoon")
print("나나이트", mesh.get_editor_property("nanite_settings"))
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
pawn = unreal.GameplayStatics.get_player_character(world, 0)
print("애니메이션 재생", pawn.mesh.is_playing(), pawn.mesh.get_position())
print("본 위치", pawn.mesh.get_socket_location("Hips"), pawn.mesh.get_socket_location("Head"))
print("가시성", pawn.mesh.get_editor_property("visible"), pawn.mesh.get_editor_property("cast_shadow"))
unreal.SystemLibrary.execute_console_command(world, "viewmode unlit")
