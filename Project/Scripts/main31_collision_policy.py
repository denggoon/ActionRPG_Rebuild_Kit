"""새 배경의 이동 충돌 보정을 적용한다. 재편입 과정에서도 같은 보정을 사용한다."""
import unreal


def apply_collision_policy(actors):
    # 메시 준비 중 프로필이 재초기화되므로 준비를 마친 뒤 수정한다.
    meshes = {c.static_mesh for a in actors for c in a.get_components_by_class(unreal.StaticMeshComponent) if c.static_mesh}
    for mesh in meshes:
        mesh.get_num_sections(0)
    mountain_count, stencil_count = 0, 0
    for actor in actors:
        is_stencil = actor.actor_has_tag('TODFixtureStencil') or actor.get_actor_label().startswith('TOD_Stencil_')
        if is_stencil:
            actor.set_actor_enable_collision(False)
        for component in actor.get_components_by_class(unreal.StaticMeshComponent):
            if is_stencil:
                component.set_collision_profile_name('NoCollision')
                component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
                stencil_count += 1
            elif component.static_mesh and 'Rocky-Mountain-8K-Texture' in component.static_mesh.get_name():
                component.set_collision_profile_name('Custom')
                component.set_collision_response_to_all_channels(unreal.CollisionResponseType.ECR_BLOCK)
                component.set_collision_response_to_channel(unreal.CollisionChannel.ECC_PAWN, unreal.CollisionResponseType.ECR_IGNORE)
                mountain_count += 1
    assert mountain_count == 1, mountain_count
    assert stencil_count == 9, stencil_count
    return {'mountains': mountain_count, 'stencils': stencil_count}
