"""기존 카메라 설정창에 파일 저장·불러오기 버튼만 추가한다."""
import unreal

assert unreal.HudLayoutEditorLibrary.add_camera_preset_controls()
asset = unreal.load_asset('/Game/UI/HUD/WBP_CameraSettings')
assert asset
assert unreal.EditorAssetLibrary.save_loaded_asset(asset, False)
print('CAMERA_PRESET_CONTROLS_SAVED')
