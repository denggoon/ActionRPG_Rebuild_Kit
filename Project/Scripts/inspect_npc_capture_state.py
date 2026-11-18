import unreal
print('GAME_WORLD',unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world())
print('ALL_WORLDS',unreal.EditorLevelLibrary.get_game_world())
w=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
print('PAWN',unreal.GameplayStatics.get_player_character(w,0) if w else None)
print('PAUSED',unreal.GameplayStatics.is_game_paused(w) if w else None)
print('ACTORS',len(unreal.GameplayStatics.get_all_actors_of_class(w,unreal.AmbientNpcActor)) if w else None)
