"""방향과 자세를 유지하고 어린이의 엉덩이를 의자 상판 안쪽에 올린다."""
import unreal,json,shutil
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
assert world.get_path_name().split('.')[0]=='/Game/Levels/MainSet14_MMO'
backup=root/'Saved/ChildSeatDepthBackup';backup.mkdir(exist_ok=True)
shutil.copy2(root/'Content/Levels/MainSet14_MMO.umap',backup/'MainSet14_MMO.umap')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
child=next(a for a in actors if isinstance(a,unreal.AmbientNpcActor) and a.actor_has_tag('Child'))
chair=next(a for a in actors if a.get_name()=='StaticMeshActor_181')
before=child.get_actor_location();axis=unreal.MathLibrary.get_right_vector(chair.get_actor_rotation());delta=before-chair.get_actor_location()
current=delta.x*axis.x+delta.y*axis.y+delta.z*axis.z
position=before+axis*(44-current)
with unreal.ScopedEditorTransaction('어린이 의자 걸터앉기 깊이 조정'):
    child.modify();child.set_actor_location(position,False,True)
assert unreal.EditorLoadingAndSavingUtils.save_map(world,'/Game/Levels/MainSet14_MMO')
report={'before':list(before.to_tuple()),'after':list(position.to_tuple()),'previous_front_offset_cm':current,'front_offset_cm':44,'inward_shift_cm':current-44,'rotation':list(child.get_actor_rotation().to_tuple()),'scale':list(child.get_actor_scale3d().to_tuple()),'mesh_changed':False}
(root/'Docs/Characters/NPCAnimation/child-seat-depth.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('CHILD_SEAT_DEPTH_SAVED_OK',report)
