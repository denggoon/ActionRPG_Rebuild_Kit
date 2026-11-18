"""에디터 월드에서 실제 플레이어의 네 단계 재질 순환을 저장 없이 검사한다."""

import unreal


world = unreal.EditorLoadingAndSavingUtils.load_map("/Game/Levels/TestLevel_Ported")
assert world, "TestLevel_Ported 맵을 불러오지 못했습니다"
character = unreal.EditorLevelLibrary.spawn_actor_from_class(
    unreal.TestLevelCharacter, unreal.Vector(0, 0, 100)
)
assert character, "검증용 플레이어 생성에 실패했습니다"
assert not character.is_stylized_look_enabled()

originals = []
for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
    for mesh in actor.get_components_by_class(unreal.MeshComponent):
        for slot in range(mesh.get_num_materials()):
            material = mesh.get_material(slot)
            if material and material.get_path_name().startswith("/Game/Ported/TestLevel/"):
                originals.append((mesh, slot, material))
assert originals

styles = []
signatures = set()
for _ in range(4):
    character.toggle_stylized_look()
    style = str(character.get_look_style())
    styles.append(style)
    signature = tuple(
        mesh.get_material(slot).get_path_name() for mesh, slot, _ in originals
    )
    assert signature not in signatures, "서로 다른 스타일이 동일한 재질 상태입니다: " + style
    signatures.add(signature)
    if not character.is_stylized_look_enabled():
        assert all(mesh.get_material(slot) == original for mesh, slot, original in originals)

assert character.get_cel_binding_count() > 0
assert len(signatures) == 4
print("재질 순환 확인:", styles, "슬롯", character.get_cel_binding_count())
