"""MainSet 레벨을 복사하고 스타일별 포스트프로세스 재질을 생성한다."""

import unreal


SOURCE_MAP = "/Game/Main_set"
TARGET_MAP = "/Game/Levels/MainSet_MMO"
SOURCE_TOON = "/Game/StylizedProvencal/Materials/MI_PP_ToonShading"
STYLE_ROOT = "/Game/Ported/MainSet/StylizedLook"
ASSETS = unreal.EditorAssetLibrary
EDIT = unreal.MaterialEditingLibrary

if not ASSETS.does_asset_exist(SOURCE_MAP):
    raise RuntimeError("Main_set 원본 맵이 MMO 프로젝트에 없습니다")
if not ASSETS.does_asset_exist(TARGET_MAP):
    if not ASSETS.duplicate_asset(SOURCE_MAP, TARGET_MAP):
        raise RuntimeError("MainSet_MMO 맵 복사에 실패했습니다")

if not unreal.EditorLevelLibrary.load_level(TARGET_MAP):
    raise RuntimeError("MainSet_MMO 맵을 열지 못했습니다")
world = unreal.EditorLevelLibrary.get_editor_world()
game_mode_blueprint = unreal.load_asset("/Game/Ported/TestLevel/BP_TestLevelGameMode")
if not game_mode_blueprint:
    raise RuntimeError("기존 Seoyoon 플레이어 GameMode 블루프린트를 찾지 못했습니다")
world.get_world_settings().set_editor_property("default_game_mode", game_mode_blueprint.generated_class())

starts = [actor for actor in unreal.EditorLevelLibrary.get_all_level_actors()
          if isinstance(actor, unreal.PlayerStart)]
if len(starts) == 2:
    test_start = max(starts, key=lambda actor: actor.get_actor_location().z)
    field_start = min(starts, key=lambda actor: actor.get_actor_location().z)
    if test_start.get_actor_location().z < 700 or field_start.get_actor_location().z > 500:
        raise RuntimeError("시작점 위치가 조사 결과와 달라 삭제를 중단합니다")
    if not unreal.get_editor_subsystem(unreal.EditorActorSubsystem).destroy_actor(test_start):
        raise RuntimeError("체크무늬 테스트 구역 시작점 제거 실패")
elif len(starts) != 1:
    raise RuntimeError(f"예상과 다른 시작점 수: {len(starts)}")

landscape_count = 0
for actor in unreal.EditorLevelLibrary.get_all_level_actors():
    if isinstance(actor, unreal.LandscapeProxy):
        actor.set_editor_property("use_dynamic_material_instance", True)
        landscape_count += 1
if landscape_count != 1:
    raise RuntimeError(f"예상과 다른 랜드스케이프 수: {landscape_count}")
if not unreal.EditorLevelLibrary.save_current_level():
    raise RuntimeError("MainSet_MMO 맵 저장에 실패했습니다")

ASSETS.make_directory(STYLE_ROOT)
styles = {
    "Zelda": {
        "Blend Intensity": 0.97,
        "Contrast": -22.0,
        "Dark Blend Amount": 0.95,
        "Light Blend Amount": 1.0,
        "Dark Tint": (0.39, 0.44, 0.55),
        "Light Tint": (0.94, 0.86, 0.69),
    },
    "Mabinogi": {
        "Blend Intensity": 0.48,
        "Contrast": -11.0,
        "Dark Blend Amount": 0.60,
        "Light Blend Amount": 0.82,
        "Dark Tint": (0.62, 0.70, 0.71),
        "Light Tint": (1.0, 0.93, 0.80),
    },
    "TreeOfSavior": {
        "Blend Intensity": 0.62,
        "Contrast": -13.0,
        "Dark Blend Amount": 0.72,
        "Light Blend Amount": 0.83,
        "Dark Tint": (0.44, 0.56, 0.59),
        "Light Tint": (1.0, 0.87, 0.67),
    },
}

for style, parameters in styles.items():
    path = f"{STYLE_ROOT}/MI_MainSet_{style}_Toon"
    if not ASSETS.does_asset_exist(path) and not ASSETS.duplicate_asset(SOURCE_TOON, path):
        raise RuntimeError(f"스타일 재질 복사 실패: {style}")
    material = unreal.load_asset(path)
    for name, value in parameters.items():
        if isinstance(value, tuple):
            EDIT.set_material_instance_vector_parameter_value(material, name, unreal.LinearColor(*value, 0.0))
        else:
            EDIT.set_material_instance_scalar_parameter_value(material, name, value)
    EDIT.update_material_instance(material)
    if not ASSETS.save_loaded_asset(material):
        raise RuntimeError(f"스타일 재질 저장 실패: {style}")

print("MAIN_SET_PORT_READY", TARGET_MAP, "landscape", landscape_count, "styles", len(styles))
