"""화산 고정 배경의 빈 통로를 덮는 단일 볼록 충돌 대신 표면 충돌을 사용한다."""
import json
from pathlib import Path
import unreal


def apply_volcano_collision_policy(actors):
    root=Path('D:/Portfolio/UnrealProjects/MMO')
    paths=set(json.loads((root/'Docs/Porting/MainSet31/VolcanoCollision/policy.json').read_text(encoding='utf-8'))['meshes'])
    components=[c for a in actors for c in a.get_components_by_class(unreal.StaticMeshComponent) if c.static_mesh and c.static_mesh.get_path_name() in paths]
    assert not any(c.is_simulating_physics() for c in components), '물리 시뮬레이션 물체에는 이 정책을 적용하지 않는다.'
    meshes={c.static_mesh for c in components}
    assert len(meshes)==len(paths), (len(meshes),len(paths))
    for mesh in meshes:
        assert mesh.get_path_name().startswith('/Game/Backgrounds/MainSet31/')
        mesh.get_num_sections(0)
        mesh.get_editor_property('body_setup').set_editor_property('collision_trace_flag',unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        assert unreal.EditorAssetLibrary.save_loaded_asset(mesh)
    return len(meshes)
