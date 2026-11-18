"""새 배경에 남아 있는 성문 후보의 크기와 지면 높이를 확인한다."""
import json
from pathlib import Path
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
rows = []
for actor in actors:
    components = actor.get_components_by_class(unreal.StaticMeshComponent)
    if not any(c.static_mesh and ('castle-gateA' in c.static_mesh.get_path_name() or 'castle-gate_new' in c.static_mesh.get_path_name()) for c in components):
        continue
    origin, extent = actor.get_actor_bounds(False)
    rows.append({'name':actor.get_name(),'label':actor.get_actor_label(),'origin':[origin.x,origin.y,origin.z],'extent':[extent.x,extent.y,extent.z],'transform':str(actor.get_actor_transform())})
(Path(unreal.Paths.project_dir())/'Docs/Porting/MainSet11/gates.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
print(rows)
