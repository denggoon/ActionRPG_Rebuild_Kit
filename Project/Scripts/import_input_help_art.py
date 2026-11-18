"""승인한 도움말 시안의 키캡과 마우스 이미지 리소스를 등록한다."""
from pathlib import Path

import unreal

root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
names = ['Mouse', 'KeyNeutral', 'KeyGold', 'KeyTeal', 'KeyBlue', 'KeyPurple', 'TabSelected']
for name in names:
    task = unreal.AssetImportTask()
    task.filename = str(root / 'SourceArt/UI/InputHelp' / (name + '.png'))
    task.destination_path = '/Game/UI/InputHelp'
    task.destination_name = 'T_' + name
    task.automated = True
    task.replace_existing = True
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.load_asset('/Game/UI/InputHelp/T_' + name)
    assert texture, name
    texture.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property('never_stream', True)
    unreal.EditorAssetLibrary.save_loaded_asset(texture, False)
print('INPUT_HELP_ART_OK')
