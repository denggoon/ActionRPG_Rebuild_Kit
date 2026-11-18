"""원본 메시 대신 동일 경로에 저장한 마네킹으로 기존 에셋 참조를 유지한다."""
import json
from pathlib import Path

import unreal

project = Path(unreal.Paths.project_dir()).resolve()
request = project.parent / 'mesh-mock-request.json'
assert request.is_file() and project.name == 'Project' and project.parent.parent.name == 'RebuildKitStaging'
assert not (project / 'Content/Levels/MainSet31_MMO.umap').exists()

assets = unreal.EditorAssetLibrary
for original, mannequin in json.loads(request.read_text(encoding='utf-8')).items():
    assert not assets.does_asset_exist(original), original
    mesh = assets.duplicate_asset(mannequin, original)
    assert isinstance(mesh, unreal.SkeletalMesh) and mesh.get_editor_property('skeleton'), original
    assert assets.save_loaded_asset(mesh, False), original

(project.parent / 'mesh-mock-result.json').write_text('{}', encoding='utf-8')
