"""가림 대응에 필요한 배경 재질과 구역 분리 상태를 읽기 전용으로 확인한다."""
import json
from pathlib import Path
import unreal

unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Levels/MainSet14_MMO')
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
masters = {}
actors = []
for actor in unreal.EditorLevelLibrary.get_all_level_actors():
    meshes = actor.get_components_by_class(unreal.StaticMeshComponent)
    for mesh in meshes:
        for material in mesh.get_materials():
            if not material:
                continue
            base = material.get_base_material()
            masters[base.get_path_name()] = {
                'blend': str(base.get_editor_property('blend_mode')),
                'attributes': base.get_editor_property('use_material_attributes'),
            }
    if meshes and any(x in actor.get_actor_label().lower() for x in ('house','roof','wall','building','church')):
        origin, extent = actor.get_actor_bounds(False)
        actors.append({'name':actor.get_actor_label(),'meshes':len(meshes),'tags':[str(t) for t in actor.tags],
                       'location':[origin.x,origin.y,origin.z],'extent':[extent.x,extent.y,extent.z],
                       'assets':[m.static_mesh.get_path_name() if m.static_mesh else '' for m in meshes]})
report = {'world': world.get_path_name(), 'masters':masters,'buildings':actors,
          'material_api':[x for x in dir(unreal.MaterialEditingLibrary) if any(s in x for s in ('input','output','expression','property'))]}
path = Path(unreal.Paths.project_dir())/'Saved/CameraOcclusionAudit.json'
path.write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(report,ensure_ascii=False))
