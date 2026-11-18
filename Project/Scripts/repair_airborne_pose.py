"""도약 끝과 공중 유지 자세를 연결하고 과도한 무릎 접힘을 줄인다."""
import unreal
import json
from pathlib import Path
root = Path(unreal.Paths.project_dir()).resolve()
folder = '/Game/Characters/Seoyoon/Locomotion'
source = unreal.load_asset(folder + '/Retargeted/A_Seoyoon_Jump')
profile = json.loads((root / 'Scripts/AnimationProfiles/Seoyoon.json').read_text(encoding='utf-8'))
settings = unreal.AnimationPostureSettings()
for field, value in profile['posture'].items():
    words = field.split('_')
    settings.set_editor_property('_' + words[0] + ''.join(word.capitalize() for word in words[1:]), value)
for name, start, end, rate, airborne in [('JumpStart', .2, .8, 1.6, False), ('Fall', .8, .8, 1, True)]:
    path = folder + '/Animations/A_Seoyoon_' + name
    assert unreal.LocomotionAnimationEditorLibrary.bake_in_place_clip(source, path, start, end, rate, airborne, name == 'JumpStart')
    clip = unreal.load_asset(path)
    if name == 'JumpStart':
        import runpy
        runpy.run_path(str(root / 'Scripts/Characters/retime_jump_start.py'))['configure'](clip)
    assert unreal.AnimationPostureBaker.bake_posture(clip, settings)
    assert unreal.EditorAssetLibrary.save_loaded_asset(clip, False)
import runpy
runpy.run_path(str(root / 'Scripts/Characters/correct_jump_posture.py'))['correct_pair'](
    unreal.load_asset(folder+'/Animations/A_Seoyoon_JumpStart'),
    unreal.load_asset(folder+'/Animations/A_Seoyoon_Fall'),
    unreal.load_asset(folder+'/Animations/A_Seoyoon_Idle'))
report_path = root / 'Docs/Porting/SeoyoonLocomotion/applied.json'
report = json.loads(report_path.read_text(encoding='utf-8'))
for row in report['definitions']:
    if row[1] == 'JumpStart':
        row[3] = .8
    if row[1] == 'Fall':
        row[2] = row[3] = .8
report['fall_method'] = '오른쪽 무릎을 과도하게 접지 않는 원본 0.8초 자세를 유지하고 도약 끝 자세와 일치시킨다.'
report_path.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
unreal.log('AIRBORNE_POSE_REPAIRED')
