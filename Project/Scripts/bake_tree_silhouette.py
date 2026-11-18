"""현재 레벨에서 큰 나무의 잎 재질 구역을 추출한다. 이동 충돌은 변경하지 않는다."""
import unreal
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Levels/MainSet14_MMO')
assert unreal.TreeSilhouetteEditorLibrary.bake_tree_profile()
profile=unreal.load_asset('/Game/Camera/Occlusion/DA_TreeSilhouette')
assert profile
print('TREE_PROFILE_SAVED')
