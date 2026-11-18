"""작업 월드를 새 실행에서 플레이 맵으로 저장해 월드 복제 충돌을 피한다."""
import unreal
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.load_level('/Game/Backgrounds/MainSet11/Main_set11')
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
assert not unreal.EditorAssetLibrary.does_asset_exist('/Game/Levels/MainSet11_MMO')
unreal.BackgroundEditorLibrary.exclude_current_level_texture_from_streaming('/Engine/EngineResources/Black.Black')
assert unreal.EditorLoadingAndSavingUtils.save_map(world,'/Game/Levels/MainSet11_MMO')
print('MAIN_SET11_PLAY_MAP_SAVED')
