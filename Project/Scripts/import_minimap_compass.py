"""시안의 원형 나침반 그림을 UI 텍스처로 가져온다."""
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve()
task=unreal.AssetImportTask()
task.set_editor_property('filename',str(root/'SourceArt/UI/MinimapCompass.png'))
task.set_editor_property('destination_path','/Game/UI/Maps')
task.set_editor_property('destination_name','T_MinimapCompass')
task.set_editor_property('automated',True)
task.set_editor_property('replace_existing',True)
task.set_editor_property('save',True)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
texture=unreal.load_asset('/Game/UI/Maps/T_MinimapCompass')
assert texture
texture.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
texture.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_UI)
texture.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
texture.set_editor_property('max_texture_size',256)
texture.set_editor_property('srgb',True)
assert unreal.EditorAssetLibrary.save_loaded_asset(texture)
print('MINIMAP_COMPASS_IMPORTED')
