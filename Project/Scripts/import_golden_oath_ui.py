"""Unity GoldenOathHUD 리소스와 원본 함수 기반 셀 재질을 생성한다."""
from pathlib import Path

import unreal


PROJECT_ROOT = Path(r"D:\Portfolio\UnrealProjects\MMO")
SOURCE_ROOT = PROJECT_ROOT / "Import" / "UnityTestLevel" / "GoldenOathHUD"


def import_file(filename: Path, destination: str, asset_name: str):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(filename))
    task.set_editor_property("destination_path", destination)
    task.set_editor_property("destination_name", asset_name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if not task.imported_object_paths:
        raise RuntimeError(f"임포트 실패: {filename}")
    return unreal.load_asset(task.imported_object_paths[0])


def import_ui_assets():
    for filename in sorted((SOURCE_ROOT / "Icons").glob("*.png")):
        texture = import_file(filename, "/Game/Ported/TestLevel/UI/Icons", filename.stem)
        texture.set_editor_property("srgb", True)
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        texture.set_editor_property("never_stream", True)
        unreal.EditorAssetLibrary.save_loaded_asset(texture)
    # TTF 임포트는 명령렛의 Slate 초기화 이전에 실행하면 엔진 5.8에서 실패한다.
    # HUD는 패키지에 포함되는 Content/Slate/Fonts의 원본 폰트를 사용한다.


def create_cel_materials():
    script = PROJECT_ROOT / "Scripts/create_unity_cel_materials.py"
    exec(compile(script.read_text(encoding="utf-8-sig"), str(script), "exec"), {"__name__": "__main__"})


import_ui_assets()
create_cel_materials()
