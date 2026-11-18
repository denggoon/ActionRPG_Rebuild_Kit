"""기존 골격·재질·물리를 보존하고 수정된 스킨 웨이트와 모든 LOD를 갱신한다."""
import json
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
mesh=unreal.load_asset('/Game/Characters/Seoyoon/SecondaryMotion/Seoyoon_SecondaryMotion/SkeletalMeshes/Seoyoon_SecondaryMotion')
skeleton=mesh.get_editor_property('skeleton')
physics=mesh.get_editor_property('physics_asset')
materials=list(mesh.get_editor_property('materials'))
parameters=unreal.ImportAssetParameters()
parameters.set_editor_property('is_automated', True)
parameters.set_editor_property('replace_existing', True)
manager=unreal.InterchangeManager.get_interchange_manager_scripted()
configure=getattr(unreal.SecondaryMotionEditorLibrary,'configure_performance_lods',None) or getattr(unreal.SecondaryMotionEditorLibrary,'configure_performance_lo_ds')
assert configure(mesh)
result=manager.reimport_asset(mesh, parameters)
assert result, '수정 모델 재임포트 실패'
assert mesh.get_editor_property('skeleton')==skeleton, '재임포트로 기존 골격 참조가 바뀜'
mesh.set_editor_property('physics_asset', physics)
mesh.set_editor_property('materials', materials)
subsystem=unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
if subsystem.get_lod_count(mesh)<3:
    assert subsystem.regenerate_lod(mesh,new_lod_count=3)
assert subsystem.get_lod_count(mesh)==3
assert mesh.get_editor_property('skeleton')==skeleton
assert mesh.get_editor_property('physics_asset')==physics
assert unreal.EditorAssetLibrary.save_loaded_asset(mesh,False)
report={'mesh':mesh.get_path_name(),'skeleton':skeleton.get_path_name(),'physics':physics.get_path_name() if physics else None,
        'lod_vertices':[subsystem.get_num_verts(mesh,i) for i in range(subsystem.get_lod_count(mesh))],
        'materials':[slot.material_interface.get_path_name() if slot.material_interface else None for slot in mesh.get_editor_property('materials')]}
(root/'Docs/Animation/SurfaceSeams/import.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('SURFACE_BOUNDARIES_REIMPORTED',report)
