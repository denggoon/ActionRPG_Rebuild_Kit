"""원본과 편입 맵의 식생 인스턴스를 저장 없이 비교한다."""
import json
from pathlib import Path
import unreal

source = Path(unreal.Paths.project_dir()).name == 'gg'
map_path = '/Game/Main_set14' if source else '/Game/Levels/MainSet14_MMO'
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(map_path)
rows = []
for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    for component in actor.get_components_by_class(unreal.InstancedStaticMeshComponent):
        mesh = component.get_editor_property('static_mesh')
        if mesh:
            rows.append({'actor':actor.get_name(),'component':component.get_name(),'mesh':mesh.get_name(),'instances':component.get_instance_count()})
output = Path('D:/Portfolio/UnrealProjects/MMO/Docs/Porting/MainSet14')/('source-foliage.json' if source else 'integrated-foliage.json')
output.write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
print('BACKGROUND_FOLIAGE_INSPECTED',map_path,len(rows),sum(r['instances'] for r in rows))

