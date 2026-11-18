"""원본 레벨을 읽어 기능 액터의 연결만 기록한다. 레벨은 저장하지 않는다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Levels/MainSet31_MMO')
records = []
for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    if not isinstance(actor, (unreal.AmbientNpcActor, unreal.TimeOfDayController)):
        continue
    row = {'class': actor.get_class().get_path_name(), 'label': actor.get_actor_label(), 'properties': {}}
    for name in ['_profile', '_seated', '_greetings', '_greetDistance', '_rearmDistance', '_greetCooldown']:
        try:
            value = actor.get_editor_property(name)
            if isinstance(value, unreal.Object):
                value = {'asset': value.get_path_name()}
            elif not isinstance(value, (str, float, bool, int)):
                value = [{'asset': x.get_path_name()} for x in value]
            row['properties'][name] = value
        except Exception:
            pass
    mesh = actor.get_component_by_class(unreal.SkeletalMeshComponent)
    if mesh:
        row['mesh'] = mesh.skeletal_mesh_asset.get_path_name() if mesh.skeletal_mesh_asset else None
        cls = mesh.get_editor_property('anim_class')
        row['anim_class'] = cls.get_path_name() if cls else None
        scale = mesh.get_editor_property('relative_scale3d')
        row['scale'] = [scale.x, scale.y, scale.z]
    records.append(row)
(root / 'Docs/RebuildKit/scene-contract.json').write_text(json.dumps(records, ensure_ascii=False, indent=2), encoding='utf-8')
print('REBUILD_SCENE_COMPLETE', len(records))
