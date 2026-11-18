"""현재 조작을 Enhanced Input 에셋으로 저장하고 기존의 정상 키 설정은 유지한다."""
import json
from pathlib import Path
import unreal

ROOT = '/Game/Input'
DEFINITIONS = {
    'MoveForward': ['W', 'Up'], 'MoveBackward': ['S', 'Down'],
    'MoveLeft': ['A', 'Left'], 'MoveRight': ['D', 'Right'],
    'LookX': ['MouseX'], 'LookY': ['MouseY'],
    'ZoomIn': ['MouseScrollUp'], 'ZoomOut': ['MouseScrollDown'],
    'Orbit': ['RightMouseButton'], 'Attack': ['LeftMouseButton'],
    'Target': ['Tab'], 'PreviousTarget': ['Q'], 'NextTarget': ['E'],
    'JumpOrQuickStep': ['SpaceBar'], 'Dodge': ['LeftShift', 'RightShift', 'ThumbMouseButton'],
    **{f'Idle{i}': [key] for i, key in enumerate(['One','Two','Three','Four','Five','Six'], 1)},
    'Style': ['F2'], 'CameraPreset': ['F3'], 'Mannequin': ['F4'], 'SeoyoonBody': ['F5'], 'WithBody': ['F6'], 'ResetPosition': ['R'],
    'ScreenshotMode': ['F10'], 'ScreenshotCapture': ['F7'], 'ScreenshotExit': ['Escape'],
    'ToggleOrientation': ['F8'], 'WorldMap': ['M'], 'Guard': ['ThumbMouseButton2'],
}
tools = unreal.AssetToolsHelpers.get_asset_tools()

def create(name, cls):
    path = ROOT + '/' + name
    existing = unreal.load_asset(path)
    if existing:
        assert isinstance(existing, cls), path
        return existing, False
    factory = unreal.DataAssetFactory()
    factory.set_editor_property('data_asset_class', cls)
    return tools.create_asset(name, ROOT, cls, factory), True

game, new_game = create('IMC_Gameplay', unreal.InputMappingContext)
debug, new_debug = create('IMC_Development', unreal.InputMappingContext)
for context in (game, debug):
    mappings = context.get_editor_property('default_key_mappings').mappings
    if mappings and all(mapping.key.export_text() == '(' for mapping in mappings):
        context.unmap_all()
        if context == game:
            new_game = True
        else:
            new_debug = True
manifest = []
for name, keys in DEFINITIONS.items():
    action, fresh = create('IA_' + name, unreal.InputAction)
    if fresh:
        action.set_editor_property('value_type', unreal.InputActionValueType.AXIS1D if name in ('LookX','LookY') else unreal.InputActionValueType.BOOLEAN)
        unreal.EditorAssetLibrary.save_loaded_asset(action)
    development = name.startswith('Idle') or name in ('Style','CameraPreset','Mannequin','SeoyoonBody','WithBody','ResetPosition')
    context, fresh_context = (debug, new_debug) if development else (game, new_game)
    if fresh_context or fresh or name in ('Style','CameraPreset','Mannequin','SeoyoonBody','WithBody'):
        context.unmap_all_keys_from_action(action)
        for key in keys:
            input_key = unreal.Key()
            assert input_key.import_text(key)
            assert input_key.export_text() == key
            context.map_key(action, input_key)
    manifest.append({'action': action.get_path_name(), 'context': context.get_path_name(), 'keys': keys})
for context in (game, debug):
    assert context.get_editor_property('default_key_mappings').mappings
    assert unreal.EditorAssetLibrary.save_loaded_asset(context, only_if_is_dirty=False)
out = Path(unreal.Paths.project_dir()) / 'Docs/InputMigration/assets.json'
out.write_text(json.dumps(manifest, ensure_ascii=False, indent=2), encoding='utf-8')
print('GAMEPLAY_INPUT_ASSETS_OK', len(manifest))
