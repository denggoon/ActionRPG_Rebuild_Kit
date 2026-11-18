"""Unity의 독립 Shader Graph 수식을 Unreal의 스타일별 마스터 재질로 옮긴다."""

import json
from pathlib import Path

import unreal


UNITY_GRAPH_DIR = Path("D:/Portfolio/UnityProjects/MMO_Unity6000_4_8_f1/Assets/Art/StylizedLook/Graphs")
FOLDER = "/Game/Ported/TestLevel/StylizedLook"
EDIT = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()


def graph_body(name):
    decoder = json.JSONDecoder()
    source = (UNITY_GRAPH_DIR / (name + ".shadergraph")).read_text(encoding="utf-8-sig")
    position = 0
    while position < len(source):
        while position < len(source) and source[position].isspace():
            position += 1
        if position >= len(source):
            break
        item, position = decoder.raw_decode(source, position)
        if item.get("m_FunctionName") == "StylizedLighting":
            return item["m_FunctionBody"].replace("Result =", "float3 Result =", 1) + "\nreturn Result;"
    raise ValueError(name + "에서 StylizedLighting을 찾지 못했습니다")


def connect(node, custom, name, output=""):
    assert EDIT.connect_material_expressions(node, output, custom, name), name


def build(style, suffix):
    path = FOLDER + "/M_Unity" + style
    master = unreal.load_asset(path) if ASSETS.does_asset_exist(path) else TOOLS.create_asset(
        "M_Unity" + style, FOLDER, unreal.Material, unreal.MaterialFactoryNew()
    )
    EDIT.delete_all_material_expressions(master)
    master.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    master.set_editor_property("two_sided", True)
    for usage in (
        unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH,
        unreal.MaterialUsage.MATUSAGE_NANITE,
        unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES,
    ):
        EDIT.set_base_material_usage(master, usage)

    custom = EDIT.create_material_expression(master, unreal.MaterialExpressionCustom, 0, 0)
    custom.set_editor_property("code", graph_body("Character" + style))
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    names = (
        "Normal", "View", "LightDirection", "Base", "Threshold", "Softness", "Saturation",
        "RimPower", "RimStrength", "ShadowTint", "LightTint", "Brightness", "WorldPos",
    )
    entries = []
    for name in names:
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", name)
        entries.append(entry)
    custom.set_editor_property("inputs", entries)

    connect(EDIT.create_material_expression(master, unreal.MaterialExpressionVertexNormalWS, -700, 0), custom, "Normal")
    connect(EDIT.create_material_expression(master, unreal.MaterialExpressionCameraVectorWS, -700, 100), custom, "View")
    world = EDIT.create_material_expression(master, unreal.MaterialExpressionWorldPosition, -800, 380)
    scale = EDIT.create_material_expression(master, unreal.MaterialExpressionConstant, -800, 500)
    scale.set_editor_property("r", 0.01)
    meter_position = EDIT.create_material_expression(master, unreal.MaterialExpressionMultiply, -500, 380)
    EDIT.connect_material_expressions(world, "", meter_position, "A")
    EDIT.connect_material_expressions(scale, "", meter_position, "B")
    connect(meter_position, custom, "WorldPos")

    defaults = {
        "Threshold": 0.25, "Softness": 0.055, "Saturation": 1.08,
        "RimPower": 3.5, "RimStrength": 0.13, "Brightness": 1.18,
    }
    for name, value in defaults.items():
        node = EDIT.create_material_expression(master, unreal.MaterialExpressionScalarParameter, -500, len(name) * 50)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value", value)
        connect(node, custom, name)
    colors = {
        "LightDirection": (0.48, 0.34, 0.80, 0),
        "ShadowTint": (0.74, 0.78, 0.90, 1),
        "LightTint": (1.0, 0.96, 0.87, 1),
    }
    for name, value in colors.items():
        node = EDIT.create_material_expression(master, unreal.MaterialExpressionVectorParameter, -500, 200)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value", unreal.LinearColor(*value))
        connect(node, custom, name)

    texture = EDIT.create_material_expression(master, unreal.MaterialExpressionTextureSampleParameter2D, -800, -300)
    texture.set_editor_property("parameter_name", "BaseMap")
    texture.set_editor_property(
        "texture", unreal.load_asset("/Game/Ported/TestLevel/SeoyoonNormalized/Seoyoon_Normalized/Textures/texture_0")
        or unreal.load_asset("/Game/Ported/TestLevel/Seoyoon/Seoyoon/Textures/texture_0"),
    )
    tint = EDIT.create_material_expression(master, unreal.MaterialExpressionVectorParameter, -800, -500)
    tint.set_editor_property("parameter_name", "BaseColor")
    tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    albedo = EDIT.create_material_expression(master, unreal.MaterialExpressionMultiply, -400, -300)
    EDIT.connect_material_expressions(texture, "RGB", albedo, "A")
    EDIT.connect_material_expressions(tint, "", albedo, "B")
    connect(albedo, custom, "Base")
    EDIT.connect_material_property(custom, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    EDIT.recompile_material(master)
    assert ASSETS.save_loaded_asset(master), path

    count = 0
    for asset_path in ASSETS.list_assets(FOLDER, recursive=False, include_folder=False):
        name = asset_path.rsplit("/", 1)[-1].split(".", 1)[0]
        if not name.startswith("MI_" + suffix + "_Cel_"):
            continue
        instance = unreal.load_asset(asset_path)
        if not isinstance(instance, unreal.MaterialInstanceConstant):
            continue
        EDIT.set_material_instance_parent(instance, master)
        EDIT.update_material_instance(instance)
        assert ASSETS.save_loaded_asset(instance), asset_path
        count += 1
    print(style + " 마스터 재질 및 인스턴스 갱신:", count)
    assert count == 53


build("Mabinogi", "Mabinogi")
build("TreeOfSavior", "TreeOfSavior")
