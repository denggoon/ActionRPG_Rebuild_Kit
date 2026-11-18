"""PIE에서 원본/셀 재질의 전환과 복원을 검증한다."""
import json
from pathlib import Path
import unreal

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
player = unreal.GameplayStatics.get_player_character(world, 0)
assert player
for _ in range(4):
    if not player.is_stylized_look_enabled():
        break
    player.toggle_stylized_look()
assert not player.is_stylized_look_enabled()
components = []
for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
    for component in actor.get_components_by_class(unreal.MeshComponent):
        for slot in range(component.get_num_materials()):
            material = component.get_material(slot)
            if material and material.get_path_name().startswith('/Game/Ported/TestLevel/'):
                components.append((component, slot, material))
assert components
seen = set()
changed_counts = []
for _ in range(3):
    player.toggle_stylized_look()
    assert player.is_stylized_look_enabled()
    current = tuple(component.get_material(slot).get_path_name() for component, slot, _ in components)
    assert current not in seen
    seen.add(current)
    changed = sum(component.get_material(slot) != material for component, slot, material in components)
    assert changed > 0
    changed_counts.append(changed)
player.toggle_stylized_look()
assert not player.is_stylized_look_enabled()
assert all(component.get_material(slot) == material for component, slot, material in components)
report = {'hud': player.get_hud_verification_state(), 'material_slots': len(components), 'changed_slots': changed_counts, 'distinct_stylized_styles': len(seen), 'restored_all': True}
Path(unreal.Paths.project_dir(),'Docs/Porting/HUD-cel-verification.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(report,ensure_ascii=False))

