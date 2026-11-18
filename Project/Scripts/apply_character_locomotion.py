"""리타깃 모션을 제자리 클립으로 구성하고 새 ABP를 Seoyoon에 연결한다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
folder = '/Game/Characters/Seoyoon/Locomotion'
baseline = json.loads((root / 'Docs/Porting/SeoyoonLocomotion/baseline.json').read_text(encoding='utf-8'))
mesh = unreal.load_asset(baseline['mesh'])
clips = []
rebake = '-RebakeSeoyoon' in unreal.SystemLibrary.get_command_line()
profile = json.loads((root / 'Scripts/AnimationProfiles/Seoyoon.json').read_text(encoding='utf-8'))
posture_settings = unreal.AnimationPostureSettings()
for field, value in profile['posture'].items():
    words = field.split('_')
    property_name = '_' + words[0] + ''.join(word.capitalize() for word in words[1:])
    posture_settings.set_editor_property(property_name, value)
blueprint_settings = unreal.LocomotionBlueprintSettings()
blueprint_settings.set_editor_property('_blueprintName', profile['blueprint_name'])
blueprint_settings.set_editor_property('_blendSpaceName', profile['blend_space_name'])
blueprint_settings.set_editor_property('_parentClass', unreal.load_class(None, profile['anim_instance_class']))
blueprint_settings.set_editor_property('_walkSpeed', profile['walk_speed'])
blueprint_settings.set_editor_property('_runSpeed', profile['run_speed'])
definitions = [('Idle', 'Idle', 0.0, 8.333333, 1.0, False),
               ('Walking', 'Walk', 0.0, 0.9666666, 1.0, False),
               ('Running', 'Run', 0.0, 0.6999999, 1.0, False),
               ('Jump', 'JumpStart', 0.2, 0.8, 1.6, False),
               ('Jump', 'Fall', 0.8, 0.8, 1.0, True),
               ('Jump', 'Landing', 1.0666666, 1.6666666, 1.4, False)]
for source, name, start, end, rate, airborne in definitions:
    path = folder + '/Animations/A_Seoyoon_' + name
    if rebake or not unreal.EditorAssetLibrary.does_asset_exist(path):
        assert unreal.LocomotionAnimationEditorLibrary.bake_in_place_clip(
            unreal.load_asset(folder + '/Retargeted/A_Seoyoon_' + source), path, start, end, rate, airborne, name == 'JumpStart'), name
        assert unreal.AnimationPostureBaker.bake_posture(unreal.load_asset(path), posture_settings), name
    clip = unreal.load_asset(path)
    assert clip.get_editor_property('skeleton') == mesh.skeleton
    if name == 'JumpStart':
        import runpy
        runpy.run_path(str(root / 'Scripts/Characters/retime_jump_start.py'))['configure'](clip)
    if name == 'Walk':
        clip.set_editor_property('rate_scale', profile['walk_speed'] / 163.83)
    elif name == 'Run':
        clip.set_editor_property('rate_scale', profile['run_speed'] / 368.45)
    unreal.EditorAssetLibrary.save_loaded_asset(clip)
    clips.append(path)
import runpy
runpy.run_path(str(root / 'Scripts/Characters/correct_jump_posture.py'))['correct_pair'](
    unreal.load_asset(clips[3]), unreal.load_asset(clips[4]), unreal.load_asset(clips[0]))
abp_path = folder + '/' + profile['blueprint_name']
assert unreal.LocomotionAnimationEditorLibrary.build_locomotion_blueprint(folder, mesh, [unreal.load_asset(path) for path in clips], blueprint_settings)
abp = unreal.load_asset(abp_path)
assert abp.generated_class()
unreal.EditorAssetLibrary.save_loaded_asset(abp)
unreal.EditorAssetLibrary.save_asset(folder + '/' + profile['blend_space_name'])
blueprint = unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
defaults = unreal.get_default_object(blueprint.generated_class())
defaults.mesh.set_animation_mode(unreal.AnimationMode.ANIMATION_BLUEPRINT)
defaults.mesh.set_anim_instance_class(abp.generated_class())
defaults.set_editor_property('_idleAnimation', unreal.load_asset(clips[0]))
defaults.set_editor_property('_runAnimation', unreal.load_asset(clips[2]))
defaults.set_editor_property('_jumpAnimation', unreal.load_asset(clips[3]))
secondary_report = root / 'Docs/SecondaryMotion/applied-assets.json'
if secondary_report.exists():
    secondary = json.loads(secondary_report.read_text(encoding='utf-8'))
    secondary_mesh = unreal.load_asset(secondary['mesh'])
    if secondary_mesh:
        # 이동 ABP를 재생성해도 기존 머리카락·로브 물리 구성을 다시 연결한다.
        assert unreal.SecondaryMotionEditorLibrary.configure_secondary_motion(secondary_mesh, mesh, abp, secondary['physics'])
        defaults.mesh.set_skeletal_mesh_asset(secondary_mesh)
        unreal.EditorAssetLibrary.save_loaded_asset(abp)
        unreal.EditorAssetLibrary.save_loaded_asset(secondary_mesh)
        unreal.EditorAssetLibrary.save_asset(secondary['physics'])
        mesh = secondary_mesh
unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
unreal.EditorAssetLibrary.save_loaded_asset(blueprint)
report = {'abp': abp.get_path_name(), 'mesh': mesh.get_path_name(), 'skeleton': mesh.skeleton.get_path_name(),
          'definitions': definitions, 'clips': clips,
          'fall_method': 'Mixamo 점프 하강 구간의 자세를 고정하여 체공 시간에 따라 유지',
          'jump_physics': '기존 CharacterMovement 높이·공중 조작·2단 점프 유지'}
(root / 'Docs/Porting/SeoyoonLocomotion/applied.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('SEOYOON_ABP_APPLIED_OK', abp_path)
