"""카메라 검증 후 Unity 기본 쿼터뷰 상태로 되돌린다."""
import unreal

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
pawn = unreal.GameplayStatics.get_player_character(world, 0)
pawn.set_camera_state_for_verification(0.0, 0.0, 43.18)
