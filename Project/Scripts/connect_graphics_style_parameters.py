"""스타일 기본 모습을 보존하면서 미사용 재질 매개변수를 연결한다."""
import unreal
import json
import shutil
import hashlib
from pathlib import Path

ROOT = Path(unreal.Paths.project_dir()).resolve()
BACKUP = ROOT / 'Saved/GraphicsImplementationBackup/Assets'
LIBRARY = unreal.EditorAssetLibrary
EDIT = unreal.MaterialEditingLibrary
FOLDER = '/Game/Ported/TestLevel/StylizedLook'
report = {'changed': [], 'defaults_preserved': True}

def backup(asset):
    relative = Path('Content') / (asset.removeprefix('/Game/') + '.uasset')
    source = ROOT / relative
    destination = BACKUP / relative
    destination.parent.mkdir(parents=True, exist_ok=True)
    if not destination.exists():
        shutil.copy2(source, destination)

for name, prefix in [('M_UnityMabinogi', 'MI_Mabinogi_Cel_'), ('M_UnityTreeOfSavior', 'MI_TreeOfSavior_Cel_')]:
    path = FOLDER + '/' + name
    backup(path)
    master = unreal.load_asset(path)
    custom = EDIT.get_material_property_input_node(master, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    code = custom.get_editor_property('code')
    if name == 'M_UnityMabinogi':
        code = code.replace('albedo, 1.23)', 'albedo, Saturation)')
        code = code.replace('smoothstep(-0.20, 0.75, dot(n, l))', 'smoothstep(Threshold - Softness, Threshold + Softness, dot(n, l))')
        code = code.replace('float light = smoothstep(Threshold - Softness, Threshold + Softness, dot(n, l));', 'float light = Softness > 0.00001 ? smoothstep(Threshold - Softness, Threshold + Softness, dot(n, l)) : step(Threshold, dot(n, l));')
        defaults = {'Saturation': 1.23, 'Threshold': .275, 'Softness': .475}
        assert 'albedo, Saturation)' in code and 'Threshold - Softness' in code
    else:
        code = code.replace('saturate((dot(n, l) + 0.45) * 0.88)', 'saturate((dot(n, l) - Threshold) * 0.88)')
        old = 'float band = floor(light * 4 + 0.5) / 4;'
        new = old + '\nif (Softness > 0.00001)\n{\n    float scaled = light * 4;\n    band = (floor(scaled) + smoothstep(0.5 - Softness, 0.5 + Softness, frac(scaled))) / 4;\n}'
        if 'if (Softness >' not in code:
            code = code.replace(old, new)
        defaults = {'Threshold': -.45, 'Softness': 0}
        assert 'dot(n, l) - Threshold' in code and 'if (Softness >' in code
    custom.set_editor_property('code', code)
    EDIT.recompile_material(master)
    assert LIBRARY.save_loaded_asset(master)
    report['changed'].append(path)
    count = 0
    for instance_path in LIBRARY.list_assets(FOLDER, recursive=False, include_folder=False):
        if not instance_path.rsplit('/', 1)[-1].split('.')[0].startswith(prefix):
            continue
        instance = unreal.load_asset(instance_path)
        if not isinstance(instance, unreal.MaterialInstanceConstant):
            continue
        backup(instance_path.split('.')[0])
        for parameter, value in defaults.items():
            EDIT.set_material_instance_scalar_parameter_value(instance, parameter, value)
        EDIT.update_material_instance(instance)
        assert LIBRARY.save_loaded_asset(instance)
        report['changed'].append(instance_path)
        count += 1
    assert count == 53, (name, count)
path = FOLDER + '/M_UnityCel'
backup(path)
master = unreal.load_asset(path)
custom = EDIT.get_material_property_input_node(master, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
code = custom.get_editor_property('code').replace('float band = smoothstep(Threshold - Softness, Threshold + Softness, dot(n, l));', 'float band = Softness > 0.00001 ? smoothstep(Threshold - Softness, Threshold + Softness, dot(n, l)) : step(Threshold, dot(n, l));')
custom.set_editor_property('code', code)
EDIT.recompile_material(master)
assert LIBRARY.save_loaded_asset(master)
report['changed'].append(path)
unreal.SystemLibrary.execute_console_command(None, 'Editor.AsyncAssetCompilationFinishAll')
(ROOT / 'Saved/GraphicsImplementationBackup/material-migration.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
unreal.log('GRAPHICS_PARAMETER_CONNECTION_COMPLETE')
