"""폐기한 성문 연결 시도의 기록이며 MainSet11 최종 배경에는 적용하지 않는다."""
import json
from pathlib import Path
import unreal
editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
old = next(a for a in editor.get_all_level_actors() if a.get_name() == 'StaticMeshActor_9')
transform = old.get_actor_transform()
desired_origin, desired_extent = old.get_actor_bounds(False)
gate = editor.spawn_actor_from_class(unreal.ProximityLiftGate, transform.translation, transform.rotation.rotator())
gate.set_actor_transform(transform, False, False)
gate.set_actor_label('자동 승강 성문')
gate.set_folder_path(old.get_folder_path())
gate.get_editor_property('_frame').set_static_mesh(unreal.load_asset('/Game/Environment/Gates/SM_GateFrame'))
gate.get_editor_property('_door').set_static_mesh(unreal.load_asset('/Game/Environment/Gates/SM_GateDoor'))
for name, value in [('_liftHeight',260.0),('_openDistance',450.0),('_closeDistance',650.0),('_travelTime',.85)]:
    gate.set_editor_property(name,value)
# 원본은 아래쪽 피벗이고 완성한 메시의 피벗은 중앙이므로 외형의 중심을 맞춘다.
origin, extent = gate.get_actor_bounds(False)
gate.set_actor_location(gate.get_actor_location()+desired_origin-origin, False, True)
origin, extent = gate.get_actor_bounds(False)
assert (origin-desired_origin).length() < 1.0, (origin, desired_origin)
assert abs(extent.z-desired_extent.z) < 10.0, (extent,desired_extent)
assert editor.destroy_actor(old)
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
assert unreal.EditorLoadingAndSavingUtils.save_map(world,'/Game/Levels/MainSet11_MMO')
row={'actor':gate.get_path_name(),'location':str(gate.get_actor_location()),'source_origin':str(desired_origin),'actual_origin':str(origin),'source_extent':str(desired_extent),'actual_extent':str(extent),'lift_height':260.0,'pivot_adjusted':True}
(Path(unreal.Paths.project_dir())/'Docs/Porting/MainSet11/gate-integration.json').write_text(json.dumps(row,ensure_ascii=False,indent=2),encoding='utf-8')
print('MAIN_SET11_GATE_CONNECTED',row)
