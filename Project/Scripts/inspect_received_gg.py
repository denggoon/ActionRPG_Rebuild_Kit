"""전달받은 배경 프로젝트의 에셋과 플러그인 참조를 저장 없이 점검한다."""
import json
from pathlib import Path
import unreal

registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
assets = registry.get_assets_by_path('/Game', recursive=True)
dependencies = set()
options = unreal.AssetRegistryDependencyOptions(True, True, False, False, False)
for asset in assets:
    for dependency in registry.get_dependencies(asset.package_name, options):
        if 'tripo' in str(dependency).lower():
            dependencies.add(str(dependency))
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
loaded = level.load_level('/Game/Main_set31')
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if loaded else []
report = {'project': unreal.Paths.get_project_file_path(), 'asset_count': len(assets),
          'tripo_dependencies': sorted(dependencies), 'level': '/Game/Main_set31',
          'level_loaded': loaded, 'actor_count': len(actors)}
Path('D:/Portfolio/UnrealProjects/MMO/Saved/ReceivedGGAnalysis.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('RECEIVED_GG_ANALYSIS', report)
