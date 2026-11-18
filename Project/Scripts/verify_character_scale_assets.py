"""다시 로드한 캐릭터 크기와 실제 성벽 통로의 여유를 검사한다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir())
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Levels/MainSet14_MMO')
exec((root/'Scripts/inspect_character_world_scale.py').read_text(encoding='utf-8-sig'), {'__name__': '__main__'})
inspection = json.loads((root/'Docs/Characters/Scale/inspection.json').read_text(encoding='utf-8'))
player = inspection['player']
assert player['mesh_scale'] == [1.6]*3, player
assert player['capsule_half_height'] == 138 and player['capsule_radius'] == 48, player
assert player['mesh_location'][2] == -138, player
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
arch = next(actor for actor in actors if actor.get_name() == 'StaticMeshActor_37')
center = arch.get_actor_location() + unreal.Vector(0, 0, 140)
normal = arch.get_actor_right_vector()
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
hit = unreal.SystemLibrary.capsule_trace_single_by_profile(world, center+normal*400, center-normal*400,
    48.0, 138.0, 'Pawn', False, [actor for actor in actors if actor != arch], unreal.DrawDebugTrace.NONE, True)
assert hit is None or not hit.to_tuple()[0], str(hit)
report = {'saved_defaults_verified': True, 'visual_height_cm': player['mesh_bounds']['extent'][2]*2*1.6,
          'capsule_radius_cm': 48, 'capsule_half_height_cm': 138, 'arch_passage_blocked': False}
(root/'Docs/Characters/Scale/asset-verification.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('CHARACTER_SCALE_ASSET_VERIFIED', report)
