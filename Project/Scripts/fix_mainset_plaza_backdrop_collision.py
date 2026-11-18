"""광장을 덮는 배경 산 액터의 Pawn 충돌만 해제한다."""

import unreal


level_path = "/Game/Levels/MainSet_MMO"
unreal.EditorLoadingAndSavingUtils.load_map(level_path)
actors = unreal.EditorLevelLibrary.get_all_level_actors()
matches = [
    actor
    for actor in actors
    if actor.get_actor_label() == "Rocky-Mountain-8K-Texture_Import0005"
]
if len(matches) != 1:
    raise RuntimeError(f"대상 산 액터가 정확히 하나여야 합니다: {len(matches)}개")

actor = matches[0]
components = actor.get_components_by_class(unreal.StaticMeshComponent)
if len(components) != 1:
    raise RuntimeError(f"대상 산의 메시 컴포넌트가 정확히 하나여야 합니다: {len(components)}개")

component = components[0]
mesh = component.get_editor_property("static_mesh")
expected_mesh = "/Game/MeshyImports/Import_20261001_142612/Rocky-Mountain-8K-Texture_Import0005"
if mesh is None or not mesh.get_path_name().startswith(expected_mesh + "."):
    raise RuntimeError(f"예상과 다른 산 메시입니다: {mesh}")

channel = unreal.CollisionChannel.ECC_PAWN
before = component.get_collision_response_to_channel(channel)
print(f"PLAZA_BACKDROP_PAWN_BEFORE={before}")
if before != unreal.CollisionResponseType.ECR_BLOCK:
    raise RuntimeError("원래 Pawn 응답이 Block이 아니므로 수정하지 않습니다.")

actor.modify()
component.modify()
component.set_collision_profile_name("Custom")
component.set_collision_response_to_all_channels(unreal.CollisionResponseType.ECR_BLOCK)
component.set_collision_response_to_channel(channel, unreal.CollisionResponseType.ECR_IGNORE)
after = component.get_collision_response_to_channel(channel)
print(f"PLAZA_BACKDROP_PAWN_AFTER={after} PROFILE={component.get_collision_profile_name()}")
if after != unreal.CollisionResponseType.ECR_IGNORE:
    raise RuntimeError("Pawn 충돌 변경이 적용되지 않았습니다.")
if str(component.get_collision_profile_name()) != "Custom":
    raise RuntimeError("Custom 충돌 프로필이 적용되지 않았습니다.")

if not unreal.EditorLevelLibrary.save_current_level():
    raise RuntimeError("레벨 저장에 실패했습니다.")
print(f"PLAZA_COLLISION_FIX_SAVED={level_path} ACTOR={actor.get_name()}")
