"""야간 발광 대상의 메시·재질·배치를 저장 없이 조사한다."""
import json
from pathlib import Path
import unreal

level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.load_level('/Game/Levels/MainSet14_MMO')
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
rows = []
materials = {}
for actor in actors:
    for mesh in actor.get_components_by_class(unreal.StaticMeshComponent):
        asset = mesh.get_editor_property('static_mesh')
        if not asset:
            continue
        identity = ' '.join([actor.get_actor_label(), mesh.get_name(), asset.get_path_name()]).lower()
        if not any(token in identity for token in ['lantern', 'lamp', 'brazier', 'fire', 'torch', 'hearth', 'furnace']):
            continue
        transform = mesh.get_world_transform()
        bounds = asset.get_bounding_box()
        row = {'actor': actor.get_path_name(), 'label': actor.get_actor_label(), 'component': mesh.get_path_name(), 'class': mesh.get_class().get_name(), 'mesh': asset.get_path_name(), 'transform': str(transform), 'location': [transform.translation.x, transform.translation.y, transform.translation.z], 'local_min': [bounds.min.x, bounds.min.y, bounds.min.z], 'local_max': [bounds.max.x, bounds.max.y, bounds.max.z], 'materials': []}
        for material in mesh.get_materials():
            if not material:
                continue
            path = material.get_path_name()
            row['materials'].append(path)
            if path not in materials:
                parent = material
                while isinstance(parent, unreal.MaterialInstanceConstant):
                    parent = parent.get_editor_property('parent')
                textures = {}
                for name in unreal.MaterialEditingLibrary.get_texture_parameter_names(material):
                    value = unreal.MaterialEditingLibrary.get_material_instance_texture_parameter_value(material, name) if isinstance(material, unreal.MaterialInstanceConstant) else unreal.MaterialEditingLibrary.get_material_default_texture_parameter_value(material, name)
                    textures[str(name)] = value.get_path_name() if value else None
                materials[path] = {'parent': parent.get_path_name(), 'scalars': [str(n) for n in unreal.MaterialEditingLibrary.get_scalar_parameter_names(material)], 'vectors': [str(n) for n in unreal.MaterialEditingLibrary.get_vector_parameter_names(material)], 'textures': textures}
        if isinstance(mesh, unreal.InstancedStaticMeshComponent):
            row['instances'] = [str(mesh.get_instance_transform(i, True)) for i in range(mesh.get_instance_count())]
        rows.append(row)
output = Path(unreal.Paths.project_saved_dir(), 'NightFixtures/catalog.json')
output.write_text(json.dumps({'fixtures': rows, 'materials': materials}, ensure_ascii=False, indent=2), encoding='utf-8')
print('NIGHT_FIXTURES_INSPECTED', len(rows), len(materials))
