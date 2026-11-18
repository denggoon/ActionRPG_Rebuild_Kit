"""현재 레벨의 물 후보와 표면 정보를 읽기만 한다."""
import unreal,json
from pathlib import Path
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Levels/MainSet14_MMO')
rows=[]
for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    for component in actor.get_components_by_class(unreal.StaticMeshComponent):
        mesh=component.get_editor_property('static_mesh')
        materials=[str(component.get_material(i).get_path_name()) if component.get_material(i) else '' for i in range(component.get_num_materials())]
        text=actor.get_actor_label()+' '+(mesh.get_path_name() if mesh else '')+' '+' '.join(materials)
        if any(key in text.lower() for key in ['water','river','stream','pond']):
            origin,extent,radius=unreal.SystemLibrary.get_component_bounds(component)
            rows.append(dict(actor=actor.get_actor_label(),component=component.get_path_name(),mesh=mesh.get_path_name() if mesh else '',materials=materials,location=str(component.get_world_location()),rotation=str(component.get_world_rotation()),scale=str(component.get_world_scale()),origin=str(origin),extent=str(extent),collision=str(component.get_collision_enabled()),profile=str(component.get_collision_profile_name())))
Path(unreal.Paths.project_dir(),'Docs/WaterInteraction/surface-audit.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
print('WATER_SURFACE_COUNT',len(rows))
