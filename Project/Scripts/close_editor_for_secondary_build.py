"""검증을 마친 에디터를 정상 종료한다."""
import unreal
def close_after_reply(delta):
    unreal.unregister_slate_post_tick_callback(close_handle)
    settings = unreal.load_object(None, '/Script/PythonScriptPlugin.Default__PythonScriptPluginSettings')
    settings.set_editor_property('bRemoteExecution', False)
    unreal.SystemLibrary.quit_editor()

# 원격 요청을 처리하는 동안 연결을 파괴하지 않고 응답 후 다음 프레임에 종료한다.
close_handle = unreal.register_slate_post_tick_callback(close_after_reply)
