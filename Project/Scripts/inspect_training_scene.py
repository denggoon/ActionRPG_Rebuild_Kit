"""훈련 표적 배치 전 현재 맵과 시작점, 공격 에셋을 확인한다."""
import json
from pathlib import Path
import unreal
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
starts=[a for a in actors if isinstance(a,unreal.PlayerStart)]
data={'map':world.get_path_name(),'starts':[{'name':a.get_name(),'location':str(a.get_actor_location()),'rotation':str(a.get_actor_rotation())} for a in starts]}
out=Path(unreal.Paths.project_dir())/'Docs/Combat/Training'
out.mkdir(parents=True,exist_ok=True)
(out/'scene-before.json').write_text(json.dumps(data,ensure_ascii=False,indent=2),encoding='utf-8')
unreal.log(str(data))
