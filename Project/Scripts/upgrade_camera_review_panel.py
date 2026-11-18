"""승인된 카메라 설정 패널을 새 비교·연출 항목으로 갱신한다."""
import unreal
assert unreal.HudLayoutEditorLibrary.upgrade_camera_review_panel()
asset = unreal.load_asset('/Game/UI/HUD/WBP_CameraSettings')
assert asset and unreal.EditorAssetLibrary.save_loaded_asset(asset, False)
print('CAMERA_REVIEW_PANEL_SAVED')
