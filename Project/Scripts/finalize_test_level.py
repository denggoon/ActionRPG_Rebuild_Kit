"""임포트 좌표와 캐릭터 기본값을 보정하고 비교 자료를 기록한다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
world = unreal.EditorLoadingAndSavingUtils.load_map("/Game/Levels/TestLevel_Ported")
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
map_root = next(a for a in actors.get_all_level_actors() if a.get_actor_label() == "TestLevel_Map")
# GLTF 임포터의 (-x,z,y)를 계획의 (z,x,y)로 맞춘다.
map_root.set_actor_rotation(unreal.Rotator(yaw=-90), False)
blueprint = unreal.load_asset("/Game/Ported/TestLevel/BP_Seoyoon")
defaults = unreal.get_default_object(blueprint.generated_class())
defaults.mesh.set_relative_rotation(unreal.Rotator(yaw=-90), False, False)
scale = 1 if "SeoyoonNormalized" in defaults.mesh.get_skeletal_mesh_asset().get_path_name() else 100
defaults.mesh.set_relative_scale3d(unreal.Vector(scale, scale, scale))
unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
unreal.EditorAssetLibrary.save_loaded_asset(blueprint)
preview = actors.spawn_actor_from_class(blueprint.generated_class(), unreal.Vector(0, 0, 50))
preview.set_actor_label("Seoyoon_크기검증")
for actor in actors.get_all_level_actors():
    if actor.get_actor_label() == "NPC_Chick":
        # NPC GLB의 골격에 월드 위치가 포함되어 있으므로 중복 이동을 제거한다.
        actor.set_actor_location(unreal.Vector(), False, False)
        actor.set_actor_rotation(unreal.Rotator(yaw=-90), False)
    if isinstance(actor, unreal.DirectionalLight):
        actor.set_actor_rotation(unreal.Rotator(pitch=-45, yaw=-35), False)
info = {
    "player_bounds": str(preview.get_actor_bounds(False)),
    "mesh_bounds": str(unreal.SystemLibrary.get_component_bounds(preview.mesh)),
    "mesh_scale": str(preview.mesh.get_editor_property("relative_scale3d")),
    "map_roots": [{"name": a.get_actor_label(), "location": str(a.get_actor_location()), "bounds": str(a.get_actor_bounds(False))}
                  for a in actors.get_all_level_actors() if a.get_actor_label() in ("AAA_003", "NPC_Chick")],
}
actors.destroy_actor(preview)
unreal.EditorLoadingAndSavingUtils.save_map(world, "/Game/Levels/TestLevel_Ported")
(root / "Docs/Porting/TestLevel-geometry-check.json").write_text(json.dumps(info, ensure_ascii=False, indent=2), encoding="utf-8")
unreal.log("TESTLEVEL_GEOMETRY " + str(info))
