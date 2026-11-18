"""현재 플레이 맵의 시작 지점 부근에 지면에 맞춘 훈련 표적을 배치한다."""
import json
from pathlib import Path
import unreal
editor=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
assert 'MainSet_MMO' in world.get_path_name(), '플레이 맵을 확인해야 합니다'
actors=editor.get_all_level_actors()
starts=[a for a in actors if isinstance(a,unreal.PlayerStart)]
assert len(starts)==1
origin=starts[0].get_actor_location()
existing=[a for a in actors if isinstance(a,unreal.TrainingDummyActor)]
rows=[]
for i,(x,y) in enumerate([(400,0),(460,220),(460,440)]):
    name='TrainingDummy_'+str(i+1)
    target=next((a for a in existing if a.get_actor_label()==name),None)
    if not target:
        target=editor.spawn_actor_from_class(unreal.TrainingDummyActor,origin+unreal.Vector(x,y,0),unreal.Rotator(yaw=180))
        target.set_actor_label(name)
    placed=False
    for extra in [0,180,360,540]:
        target.set_actor_location(origin+unreal.Vector(x+extra,y,0),False,True)
        if target.snap_to_ground() and target.get_actor_location().z < origin.z-100:
            placed=True
            break
    assert placed, '접근 가능한 지면 배치를 찾지 못했습니다: '+name
    rows.append({'name':name,'location':str(target.get_actor_location())})
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
(Path(unreal.Paths.project_dir())/'Docs/Combat/Training/placement.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
unreal.log('훈련 표적 배치 완료 '+str(rows))
