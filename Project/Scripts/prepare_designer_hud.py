"""최초 이전 시 HUD 배치를 저장하며 기존 에셋은 유지한다."""
import unreal

assert unreal.HudLayoutEditorLibrary.create_designer_hud()
for path in ['/Game/UI/Fonts/F_NanumGothic', '/Game/UI/Styles/DT_HudRichText', '/Game/UI/HUD/WBP_GameHUD']:
    asset = unreal.load_asset(path)
    assert asset, path
    assert unreal.EditorAssetLibrary.save_loaded_asset(asset, False), path
assert unreal.HudLayoutEditorLibrary.verify_designer_edits()
print('DESIGNER_HUD_OK')
