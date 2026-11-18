"""현재의 편입 작업 월드를 실제 플레이 맵에 저장하고 스트리밍 항목을 정리한다."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
assert len([a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if isinstance(a,unreal.ProximityLiftGate)]) == 1
unreal.BackgroundEditorLibrary.exclude_current_level_texture_from_streaming('/Engine/EngineResources/Black.Black')
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
print('MAIN_SET11_WORK_MAP_SAVED')
