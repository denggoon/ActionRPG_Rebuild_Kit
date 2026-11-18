"""후면 비교를 위해 만든 임시 메시만 제거한다."""
import unreal
assert unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world() is None, '플레이 종료 후 정리한다.'
path='/Game/SurfaceSeamReview/SkeletalMeshes/Seoyoon_SecondaryMotion'
if unreal.EditorAssetLibrary.does_asset_exist(path):
    assert unreal.EditorAssetLibrary.delete_asset(path)
print('SURFACE_REVIEW_ASSET_REMOVED')
