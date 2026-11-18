"""Unity에서 추출한 TestLevel을 별도 언리얼 레벨로 구성한다."""

import json
from pathlib import Path

import unreal


ROOT = Path(unreal.Paths.project_dir()).resolve()
DESTINATION = "/Game/Ported/TestLevel"
LEVEL = "/Game/Levels/TestLevel_Ported"
REPORT = ROOT / "Docs/Porting/TestLevel-import-result.json"


def import_file(name, folder, scene=False):
    manager = unreal.InterchangeManager.get_interchange_manager_scripted()
    source = unreal.InterchangeManager.create_source_data(str(ROOT / "Import/UnityTestLevel" / name))
    parameters = unreal.ImportAssetParameters()
    parameters.set_editor_property("is_automated", True)
    parameters.set_editor_property("replace_existing", False)
    operation = manager.import_scene if scene else manager.import_asset
    if not operation(folder, source, parameters):
        raise RuntimeError(f"임포트 실패: {name}")


def assets_of_type(folder, asset_type):
    return [asset for path in unreal.EditorAssetLibrary.list_assets(folder)
            if isinstance(asset := unreal.load_asset(path), asset_type)]


def main():
    # 기존 사용자 레벨과 이전 성공 결과를 덮어쓰지 않는다.
    if unreal.EditorAssetLibrary.does_asset_exist(LEVEL):
        raise RuntimeError(f"이미 존재하는 포팅 레벨입니다: {LEVEL}")
    world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    import_file("TestLevel_Map.glb", DESTINATION + "/Map", scene=True)
    meshes = assets_of_type(DESTINATION + "/Map", unreal.StaticMesh)
    for mesh in meshes:
        body = mesh.get_editor_property("body_setup")
        if body:
            body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        unreal.EditorAssetLibrary.save_loaded_asset(mesh)

    import_file("Seoyoon.glb", DESTINATION + "/Seoyoon")
    import_file("NPC_Chick.glb", DESTINATION + "/NPC")
    character_class = unreal.load_class(None, "/Script/MMO.TestLevelCharacter")
    if not character_class:
        raise RuntimeError("TestLevelCharacter 클래스가 빌드되지 않았습니다.")
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", character_class)
    blueprint = tools.create_asset("BP_Seoyoon", DESTINATION, unreal.Blueprint, factory)
    if not blueprint:
        raise RuntimeError("플레이어 블루프린트 생성 실패")
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    defaults = unreal.get_default_object(blueprint.generated_class())
    skeletal_meshes = assets_of_type(DESTINATION + "/Seoyoon", unreal.SkeletalMesh)
    if not skeletal_meshes:
        raise RuntimeError("Seoyoon 스켈레탈 메시가 없습니다.")
    defaults.mesh.set_skeletal_mesh_asset(skeletal_meshes[0])
    animations = assets_of_type(DESTINATION + "/Seoyoon", unreal.AnimSequence)
    animation_map = {}
    for property_name, token in (("_idleAnimation", "Idle"), ("_runAnimation", "Run"), ("_jumpAnimation", "JumpStart")):
        matches = [animation for animation in animations if token.lower() in animation.get_name().lower()]
        if not matches:
            raise RuntimeError(f"필수 애니메이션 누락: {token}")
        defaults.set_editor_property(property_name, matches[0])
        animation_map[property_name] = matches[0].get_path_name()
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    unreal.EditorAssetLibrary.save_loaded_asset(blueprint)

    game_factory = unreal.BlueprintFactory()
    game_factory.set_editor_property("parent_class", unreal.load_class(None, "/Script/MMO.TestLevelGameMode"))
    mode = tools.create_asset("BP_TestLevelGameMode", DESTINATION, unreal.Blueprint, game_factory)
    unreal.BlueprintEditorLibrary.compile_blueprint(mode)
    unreal.get_default_object(mode.generated_class()).set_editor_property("default_pawn_class", blueprint.generated_class())
    unreal.BlueprintEditorLibrary.compile_blueprint(mode)
    unreal.EditorAssetLibrary.save_loaded_asset(mode)
    world.get_world_settings().set_editor_property("default_game_mode", mode.generated_class())

    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    start = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, 0, 120))
    start.set_actor_label("플레이어 시작점")
    sun = actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 2000), unreal.Rotator(pitch=-45, yaw=-35))
    sun.light_component.set_editor_property("intensity", 3.0)
    actors.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 1000))
    actors.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector())

    npc_meshes = assets_of_type(DESTINATION + "/NPC", unreal.SkeletalMesh)
    if npc_meshes:
        npc = actors.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(-1173.2, 3287.5, 0))
        npc.set_actor_label("NPC_Chick")
        npc.skeletal_mesh_component.set_skeletal_mesh_asset(npc_meshes[0])
        idle = next((a for a in assets_of_type(DESTINATION + "/NPC", unreal.AnimSequence) if "stand" in a.get_name().lower()), None)
        if idle:
            npc.skeletal_mesh_component.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
            npc.skeletal_mesh_component.override_animation_data(idle, True, True, 0.0, 1.0)

    if not unreal.EditorLoadingAndSavingUtils.save_map(world, LEVEL):
        raise RuntimeError("레벨 저장 실패")
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    report = {
        "level": LEVEL,
        "static_meshes": len(meshes),
        "actors": [{"label": actor.get_actor_label(), "class": actor.get_class().get_name(),
                    "location": str(actor.get_actor_location())} for actor in actors.get_all_level_actors()],
        "player_mesh": skeletal_meshes[0].get_path_name(),
        "animations": animation_map,
        "status": "임포트 및 저장 완료, 플레이 비교 필요",
    }
    REPORT.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    unreal.log("TESTLEVEL_IMPORT_COMPLETE " + str(REPORT))


try:
    main()
except Exception as error:
    REPORT.write_text(json.dumps({"status": "실패", "error": str(error)}, ensure_ascii=False, indent=2), encoding="utf-8")
    raise
