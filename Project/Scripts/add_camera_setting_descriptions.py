"""기존 카메라 패널의 배치와 스타일을 보존하며 설명만 추가한다."""
import unreal

assert unreal.HudLayoutEditorLibrary.add_camera_setting_descriptions()
asset = unreal.load_asset('/Game/UI/HUD/WBP_CameraSettings')
assert asset
assert unreal.EditorAssetLibrary.save_loaded_asset(asset, False)
print('CAMERA_DESCRIPTIONS_SAVED')
