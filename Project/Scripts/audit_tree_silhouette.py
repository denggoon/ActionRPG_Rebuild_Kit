"""레벨의 나무·식생 메시와 조회 충돌 차이를 읽기 전용으로 기록한다."""
import json
from pathlib import Path
import unreal
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Levels/MainSet14_MMO')
items=[]
for actor in unreal.EditorLevelLibrary.get_all_level_actors():
    for component in actor.get_components_by_class(unreal.StaticMeshComponent):
        mesh=component.static_mesh
        if not mesh:
            continue
        name=(actor.get_actor_label()+' '+mesh.get_name()).lower()
        if not any(word in name for word in ['tree','leaves','leaf','foliage','bush']):
            continue
        body=mesh.get_editor_property('body_setup')
        origin,extent=actor.get_actor_bounds(False)
        items.append({'actor':actor.get_actor_label(),'component':component.get_name(),'class':component.get_class().get_name(),'mesh':mesh.get_path_name(),'collision':str(component.get_collision_enabled()),'trace':str(body.get_editor_property('collision_trace_flag')) if body else '', 'simple_shapes':unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem).get_simple_collision_count(mesh),'bounds':[list(origin.to_tuple()),list(extent.to_tuple())],'materials':[m.get_path_name() for m in component.get_materials() if m]})
path=Path(unreal.Paths.project_dir())/'Saved/TreeSilhouetteAudit.json'
path.write_text(json.dumps(items,ensure_ascii=False,indent=2),encoding='utf-8')
print('TREE_SILHOUETTE_AUDIT',len(items))
