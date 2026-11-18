"""원본을 저장하지 않고 재구축용 의존성과 블루프린트 기본값을 조사한다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
options = unreal.AssetRegistryDependencyOptions()
for field in ['include_soft_package_references', 'include_hard_package_references', 'include_soft_management_references', 'include_hard_management_references']:
    options.set_editor_property(field, True)
hard_options = unreal.AssetRegistryDependencyOptions()
hard_options.set_editor_property('include_hard_package_references', True)
hard_options.set_editor_property('include_soft_package_references', False)
hard_options.set_editor_property('include_hard_management_references', False)
hard_options.set_editor_property('include_soft_management_references', False)
rows = []
for asset in registry.get_assets_by_path('/Game', recursive=True):
    package = str(asset.package_name)
    file = root / 'Content' / (package[6:] + '.uasset')
    if not file.exists():
        file = file.with_suffix('.umap')
    rows.append({'package': package, 'class': str(asset.asset_class_path.asset_name),
                 'bytes': file.stat().st_size if file.exists() else 0,
                 'dependencies': sorted(str(x) for x in registry.get_dependencies(package, options)),
                 'hard_dependencies': sorted(str(x) for x in registry.get_dependencies(package, hard_options))})
out = root / 'Docs/RebuildKit'
out.mkdir(parents=True, exist_ok=True)
(out / 'asset-registry.json').write_text(json.dumps(rows, ensure_ascii=False, indent=2), encoding='utf-8')
bp = unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
character = unreal.get_default_object(bp.generated_class())
values = {}
for name in ['_idleAnimation', '_runAnimation', '_jumpAnimation']:
    try:
        value = character.get_editor_property(name)
        values[name] = value.get_path_name() if value else None
    except Exception as error:
        values[name] = str(error)
components = []
for component in character.get_components_by_class(unreal.ActorComponent):
    record = {'name': component.get_name(), 'class': component.get_class().get_name()}
    for name in ['skeletal_mesh_asset', 'anim_class', '_settings', '_attackSet', '_profile']:
        try:
            value = component.get_editor_property(name)
            if value:
                record[name] = value.get_path_name()
        except Exception:
            pass
    components.append(record)
(out / 'player-defaults.json').write_text(json.dumps({'values': values, 'components': components}, ensure_ascii=False, indent=2), encoding='utf-8')
print('REBUILD_AUDIT_COMPLETE', len(rows))
