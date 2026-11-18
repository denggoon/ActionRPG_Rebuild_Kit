"""배경 식생을 비교하고 화로 내부에 겹친 흔들리는 풀만 기존 보정처럼 제외한다."""
import json
from pathlib import Path
from collections import Counter
import unreal

root = Path(unreal.Paths.project_dir())
output = root / 'Docs/Porting/MainSet31'
source = json.loads((output / 'source.json').read_text(encoding='utf-8'))
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.load_level('/Game/Levels/MainSet31_MMO')
actors = list(unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors())
expected = Counter()
for row in source['actors']:
    for mesh in row['meshes']:
        if mesh['instances'] is not None and mesh['mesh']:
            expected[mesh['mesh'].split('.')[-1]] += mesh['instances']
before = Counter()
removed = Counter()
for actor in actors:
    for component in actor.get_components_by_class(unreal.InstancedStaticMeshComponent):
        if component.static_mesh:
            before[component.static_mesh.get_name()] += component.get_instance_count()
assert before == expected, '편입 전에 원본의 식생 수가 달라졌습니다.'
for brazier in [a for a in actors if a.actor_has_tag('TODBrazier')]:
    base = brazier.get_actor_location()
    component = brazier.get_component_by_class(unreal.StaticMeshComponent)
    minimum, maximum = component.get_local_bounds()
    radius = max(abs(minimum.x), abs(minimum.y), abs(maximum.x), abs(maximum.y)) * brazier.get_actor_scale3d().x + 35
    for actor in actors:
        for instances in actor.get_components_by_class(unreal.InstancedStaticMeshComponent):
            mesh = instances.static_mesh
            if not mesh or mesh.get_bounds().box_extent.z > 125 or not any(t in mesh.get_name().lower() for t in ('grass', 'flower', 'fern', 'bush', 'plant', 'weed')):
                continue
            indices = []
            for index in range(instances.get_instance_count()):
                position = instances.get_instance_transform(index, world_space=True).translation
                if abs(position.x-base.x) < radius and abs(position.y-base.y) < radius and abs(position.z-base.z) < 250:
                    indices.append(index)
            if indices:
                assert instances.remove_instances(indices)
                removed[mesh.get_name()] += len(indices)
if removed:
    assert level.save_current_level()
report = {'source_foliage': dict(expected), 'migrated_foliage_before_cleanup': dict(before), 'brazier_overlap_removed': dict(removed), 'preserved_foliage': sum(before.values()) - sum(removed.values())}
(output / 'foliage.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('MAIN31_FOLIAGE_VERIFIED', sum(before.values()), '화로 겹침 제외', sum(removed.values()))
