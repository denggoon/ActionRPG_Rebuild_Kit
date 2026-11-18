"""기존 HUD 편집값을 보존하면서 카메라 설정 에셋과 회전 아이콘을 추가한다."""
import unreal

task = unreal.AssetImportTask()
task.filename = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir() + 'SourceArt/UI/screen_rotation.png')
task.destination_path = '/Game/UI/HUD/Icons'
task.destination_name = 'T_ScreenRotation'
task.automated = True
task.save = True
if not unreal.EditorAssetLibrary.does_asset_exist('/Game/UI/HUD/Icons/T_ScreenRotation'):
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
texture = unreal.load_asset('/Game/UI/HUD/Icons/T_ScreenRotation')
assert texture
texture.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
texture.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI)
unreal.EditorAssetLibrary.save_loaded_asset(texture, False)
assert unreal.HudLayoutEditorLibrary.create_camera_settings_hud()
for path in ['/Game/UI/HUD/WBP_CameraSettings', '/Game/UI/HUD/WBP_GameHUD']:
    asset = unreal.load_asset(path)
    assert asset, path
    assert unreal.EditorAssetLibrary.save_loaded_asset(asset, False), path
print('CAMERA_SETTINGS_ASSETS_OK')
