"""Unity의 세 가지 셀 룩 파라미터를 Unreal 재질 인스턴스로 복제한다."""
import unreal


FOLDER = "/Game/Ported/TestLevel/StylizedLook"
ASSETS = unreal.EditorAssetLibrary
EDIT = unreal.MaterialEditingLibrary


def configure(material, style, character):
    if style == "Mabinogi":
        floats = {
            "Brightness": 1.05 if character else 1.08,
            "Saturation": 1.12 if character else 1.16,
            "Softness": 0.18 if character else 0.38,
            "Threshold": 0.15,
            "RimStrength": 0.18 if character else 0.045,
        }
        shadow = (0.84, 0.90, 1.00) if character else (0.82, 0.91, 0.95)
        light = (1.05, 1.06, 0.98)
        direction = (0.40, 0.34, 0.85) if character else (-0.25, 0.25, 0.90)
    else:
        floats = {
            "Brightness": 1.20 if character else 1.27,
            "Saturation": 0.93 if character else 0.88,
            "Softness": 0.06 if character else 0.12,
            "Threshold": 0.26,
            "RimStrength": 0.12 if character else 0.025,
        }
        shadow = (0.60, 0.68, 0.82) if character else (0.57, 0.69, 0.78)
        light = (1.08, 1.00, 0.86)
        direction = (0.48, 0.34, 0.80) if character else (-0.35, 0.42, 0.80)

    for name, value in floats.items():
        EDIT.set_material_instance_scalar_parameter_value(material, name, value)
    for name, rgb in {
        "ShadowTint": shadow,
        "LightTint": light,
        "LightDirection": direction,
    }.items():
        EDIT.set_material_instance_vector_parameter_value(
            material, name, unreal.LinearColor(*rgb, 1.0)
        )
    EDIT.update_material_instance(material)
    ASSETS.save_loaded_asset(material)


created = 0
for path in ASSETS.list_assets(FOLDER, recursive=False, include_folder=False):
    name = path.rsplit("/", 1)[-1].split(".", 1)[0]
    if not name.startswith("MI_Cel_"):
        continue
    original = unreal.load_asset(path)
    if not isinstance(original, unreal.MaterialInstanceConstant):
        continue
    character = "_Character_" in name or "Seoyoon" in name or "Chick" in name
    for style in ("Mabinogi", "TreeOfSavior"):
        destination = f"{FOLDER}/MI_{style}_{name[3:]}"
        if not ASSETS.does_asset_exist(destination):
            assert ASSETS.duplicate_asset(path, destination), destination
        variant = unreal.load_asset(destination)
        configure(variant, style, character)
        created += 1

print(f"스타일 재질 인스턴스 준비 완료: {created}개")
