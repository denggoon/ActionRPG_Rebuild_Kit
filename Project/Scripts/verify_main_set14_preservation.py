"""시험용 배치만 제외하고 원본 배경의 위치와 식생을 보존했는지 확인한다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir())
output = root/'Docs/Porting/MainSet14'
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.load_level('/Game/Levels/MainSet14_MMO')
editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
removed = []
for actor in editor.get_all_level_actors():
    if actor.get_actor_label() in {'Meshy_SkeletalMesh_서윤_Import0001', '서윤_Import2'}:
        removed.append(actor.get_name())
        assert editor.destroy_actor(actor)
assert unreal.BackgroundEditorLibrary.rebuild_current_level_texture_streaming()
assert level.save_current_level()
actors = editor.get_all_level_actors()
by_name = {actor.get_name(): actor for actor in actors}
original = json.loads((output/'source-placements.json').read_text(encoding='utf-8'))
excluded = {'PlayerStart', 'SkeletalMeshActor_2', 'SkeletalMeshActor_5'}
checked = 0
for row in original:
    if row['name'] in excluded:
        continue
    assert row['name'] in by_name, row['name']
    actor = by_name[row['name']]
    assert (actor.get_actor_location()-unreal.Vector(*row['location'])).length() < 0.01, row['name']
    assert (actor.get_actor_scale3d()-unreal.Vector(*row['scale'])).length() < 0.001, row['name']
    rotation = actor.get_actor_rotation()
    assert max(abs(value-original_value) for value, original_value in zip([rotation.pitch, rotation.yaw, rotation.roll], row['rotation'])) < 0.001, row['name']
    checked += 1
foliage = []
for actor in actors:
    for component in actor.get_components_by_class(unreal.InstancedStaticMeshComponent):
        if component.static_mesh:
            foliage.append({'mesh': component.static_mesh.get_name(), 'instances': component.get_instance_count()})
from collections import Counter
def counts(rows):
    result = Counter()
    for row in rows:
        result[row['mesh']] += row['instances']
    return result
assert counts(foliage) == counts(json.loads((output/'source-foliage.json').read_text(encoding='utf-8')))
npcs = [actor for actor in actors if actor.get_actor_label().startswith(('Meshy_SkeletalMesh_innkeeper', 'Meshy_SkeletalMesh_village_girl'))]
assert len(npcs) == 2
report = {'preserved_placements': checked, 'removed_test_characters': ['SkeletalMeshActor_2', 'SkeletalMeshActor_5'],
          'preserved_npc_actors': [actor.get_actor_label() for actor in npcs], 'foliage_components': len(foliage),
          'foliage_instances': sum(row['instances'] for row in foliage), 'foliage_counts_match': True}
(output/'preservation.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('MAIN_SET14_PRESERVATION_OK', report)
