"""트오세 전용 수채화 지면 원화를 언리얼 텍스처로 가져온다."""

from pathlib import Path

import unreal


project = Path(unreal.Paths.project_dir())
destination = "/Game/Ported/MainSet/StylizedLook/Textures"
unreal.EditorAssetLibrary.make_directory(destination)

sources = {
    "T_ToS_MeadowWatercolor": project / "SourceArt/TreeOfSavior/MeadowWatercolor.png",
    "T_ToS_EarthWatercolor": project / "SourceArt/TreeOfSavior/EarthWatercolor.png",
}
tasks = []
for name, path in sources.items():
    if not path.is_file():
        raise RuntimeError(f"원화 파일이 없습니다: {path}")
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(path))
    task.set_editor_property("destination_path", destination)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", False)
    task.set_editor_property("save", True)
    tasks.append(task)

unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for name in sources:
    asset = unreal.load_asset(f"{destination}/{name}")
    if not isinstance(asset, unreal.Texture2D):
        raise RuntimeError(f"텍스처 가져오기 실패: {name}")
    unreal.log(f"TREE_OF_SAVIOR_TEXTURE_IMPORTED {asset.get_path_name()}")
