import unreal
if 'state' in globals() and 'handle' in state: unreal.unregister_slate_post_tick_callback(state['handle'])
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_request_end_play()
