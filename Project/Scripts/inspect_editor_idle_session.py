import unreal
s=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
print('EDITOR',s.get_editor_world(),'GAME',s.get_game_world())
print('DIRTY_MAPS',[p.get_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()])
print('DIRTY_ASSETS',[p.get_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()])
