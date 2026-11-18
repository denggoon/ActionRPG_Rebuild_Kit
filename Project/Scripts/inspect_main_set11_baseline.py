"""현재 플레이 맵의 시작 지점과 훈련·성문 배치를 기록한다."""
import json
from pathlib import Path
import unreal

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
rows = []
for actor in actors:
    if isinstance(actor, (unreal.PlayerStart, unreal.TrainingDummyActor, unreal.ProximityLiftGate)):
        t = actor.get_actor_transform()
        p, r, s = t.translation, t.rotation.rotator(), t.scale3d
        row = {'name':actor.get_name(),'label':actor.get_actor_label(),'class':actor.get_class().get_path_name(),'location':[p.x,p.y,p.z],'rotation':[r.pitch,r.yaw,r.roll],'scale':[s.x,s.y,s.z]}
        if isinstance(actor, unreal.ProximityLiftGate):
            row['settings'] = {name:actor.get_editor_property(name) for name in ['_liftHeight','_openDistance','_closeDistance','_travelTime']}
        rows.append(row)
root = Path(unreal.Paths.project_dir())
output = root/'Docs/Porting/MainSet11'
output.mkdir(parents=True,exist_ok=True)
(output/'baseline.json').write_text(json.dumps({'map':world.get_path_name(),'placements':rows},ensure_ascii=False,indent=2),encoding='utf-8')
print('MAIN_SET11_BASELINE',world.get_path_name(),rows)
