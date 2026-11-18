"""새 배경 사본의 기본 재질과 통로 충돌, 스트리밍 식별자를 정리한다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir())
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.load_level('/Game/Levels/MainSet14_MMO')
exec((root/'Scripts/fix_background_default_texture_14.py').read_text(encoding='utf-8-sig'), {'__name__': '__main__'})
exec((root/'Scripts/inspect_main_set14_texture_guids.py').read_text(encoding='utf-8-sig'), {'__name__': '__main__'})
guid_report = json.loads((root/'Docs/Porting/MainSet14/texture-guids.json').read_text(encoding='utf-8'))
repairs = []
for guid, paths in guid_report['duplicates'].items():
    for path in paths:
        if path.startswith('/Game/Backgrounds/MainSet14/'):
            assert unreal.BackgroundEditorLibrary.regenerate_texture_lighting_guid(path)
            assert unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
            repairs.append({'path': path, 'previous_guid': guid, 'new_guid': unreal.BackgroundEditorLibrary.get_texture_lighting_guid(path)})
    assert len(set(unreal.BackgroundEditorLibrary.get_texture_lighting_guid(path) for path in paths)) == len(paths), paths
(root/'Docs/Porting/MainSet14/texture-guid-repair.json').write_text(json.dumps(repairs,ensure_ascii=False,indent=2),encoding='utf-8')
editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
arches = [actor for actor in editor.get_all_level_actors() if actor.get_name() == 'StaticMeshActor_37']
assert len(arches) == 1
arch_mesh = arches[0].get_component_by_class(unreal.StaticMeshComponent).static_mesh
assert arch_mesh.get_path_name().startswith('/Game/Backgrounds/MainSet14/'), arch_mesh.get_path_name()
arch_mesh.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
assert unreal.EditorAssetLibrary.save_loaded_asset(arch_mesh)
assert unreal.BackgroundEditorLibrary.rebuild_current_level_texture_streaming()
unreal.BackgroundEditorLibrary.exclude_current_level_texture_from_streaming('/Engine/EngineResources/Black.Black')
assert level.save_current_level()
print('MAIN_SET14_FINALIZED', len(repairs))
