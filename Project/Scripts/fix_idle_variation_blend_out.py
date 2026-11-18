"""대기 몽타주의 자동 복귀 설정만 수정한다."""
import unreal

folder = '/Game/Characters/Seoyoon/IdleVariations/Montages'
paths = unreal.EditorAssetLibrary.list_assets(folder, recursive=False, include_folder=False)
changed = []
for path in paths:
    montage = unreal.load_asset(path)
    if not isinstance(montage, unreal.AnimMontage):
        continue
    montage.set_editor_property('enable_auto_blend_out', True)
    blend = montage.get_editor_property('blend_out')
    blend.set_editor_property('blend_time', 0.15)
    montage.set_editor_property('blend_out', blend)
    assert unreal.EditorAssetLibrary.save_loaded_asset(montage, False)
    changed.append(path)
assert len(changed) == 5, changed
print('IDLE_AUTO_RETURN_ASSETS_OK', changed)
