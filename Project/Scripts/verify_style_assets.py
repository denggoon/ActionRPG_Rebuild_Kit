"""새 그래픽 풍 재질의 수량, 부모, 대표 파라미터를 검사한다."""

import unreal


folder = "/Game/Ported/TestLevel/StylizedLook"
assets = unreal.EditorAssetLibrary
editing = unreal.MaterialEditingLibrary

for style in ("Mabinogi", "TreeOfSavior"):
    parent = unreal.load_asset(f"{folder}/M_Unity{style}")
    assert isinstance(parent, unreal.Material), style
    instances = []
    for path in assets.list_assets(folder, recursive=False, include_folder=False):
        name = path.rsplit("/", 1)[-1].split(".", 1)[0]
        if name.startswith(f"MI_{style}_Cel_"):
            instance = unreal.load_asset(path)
            assert isinstance(instance, unreal.MaterialInstanceConstant), path
            assert instance.get_editor_property("parent") == parent, path
            assert editing.get_material_instance_scalar_parameter_value(instance, "Brightness") > 0, path
            instances.append(instance)
    assert len(instances) == 53, (style, len(instances))
    print(style, "독립 마스터와 53개 인스턴스 확인")
