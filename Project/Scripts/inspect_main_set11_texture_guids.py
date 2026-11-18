"""플레이 맵에 함께 참조된 텍스처의 식별자 중복을 조사한다."""
import json
from pathlib import Path
import unreal
registry=unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
options=unreal.AssetRegistryDependencyOptions(True,True,True,True,False)
pending,visited=['/Game/Levels/MainSet11_MMO'],set()
groups={}
errors=[]
while pending:
    package=pending.pop()
    if package in visited:
        continue
    visited.add(package)
    if package.startswith('/Game/'):
        pending.extend(str(d) for d in registry.get_dependencies(package,options))
        for data in registry.get_assets_by_package_name(package):
            if str(data.asset_class_path.asset_name).startswith('Texture'):
                asset=data.get_asset()
                try:
                    guid=unreal.BackgroundEditorLibrary.get_texture_lighting_guid(asset.get_path_name())
                    groups.setdefault(guid,[]).append(asset.get_path_name())
                except Exception as error:
                    errors.append(str(error))
duplicates={guid:paths for guid,paths in groups.items() if len(paths)>1}
report={'textures':sum(len(p) for p in groups.values()),'duplicates':duplicates,'errors':errors}
(Path(unreal.Paths.project_dir())/'Docs/Porting/MainSet11/texture-guids.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('MAIN_SET11_TEXTURE_GUIDS',report)
if '-RepairMainSet11TextureGuids' in unreal.SystemLibrary.get_command_line():
    repaired=[]
    for guid,paths in duplicates.items():
        for path in paths:
            if path.startswith('/Game/Backgrounds/MainSet11/'):
                assert unreal.BackgroundEditorLibrary.regenerate_texture_lighting_guid(path), path
                assert unreal.EditorAssetLibrary.save_asset(path,only_if_is_dirty=False),path
                repaired.append({'path':path,'previous_guid':guid,'new_guid':unreal.BackgroundEditorLibrary.get_texture_lighting_guid(path)})
    assert repaired, '중복된 새 편입 텍스처가 없습니다.'
    for guid,paths in duplicates.items():
        current=[unreal.BackgroundEditorLibrary.get_texture_lighting_guid(path) for path in paths]
        assert len(set(current))==len(current),paths
    (Path(unreal.Paths.project_dir())/'Docs/Porting/MainSet11/texture-guid-repair.json').write_text(json.dumps(repaired,ensure_ascii=False,indent=2),encoding='utf-8')
    print('MAIN_SET11_TEXTURE_GUID_REPAIRED',len(repaired))
