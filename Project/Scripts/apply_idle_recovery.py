"""기본 팔 자세를 대칭으로 맞추고 정지 복귀의 보간 시간을 늘린다."""
import json
import shutil
import runpy
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
backup=root/'Saved/IdleRecoveryBackup'
def preserve(path):
    source=root/'Content'/(path.split('.')[0].removeprefix('/Game/')+'.uasset')
    destination=backup/source.relative_to(root/'Content')
    destination.parent.mkdir(parents=True,exist_ok=True)
    if not destination.exists():
        shutil.copy2(source,destination)

idle=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_Idle')
preserve(idle.get_path_name())
assert unreal.LocomotionAnimationEditorLibrary.mirror_idle_arm(idle)
assert unreal.EditorAssetLibrary.save_loaded_asset(idle,False)
paths=['/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_Landing']
paths+=['/Game/Characters/Seoyoon/IdleVariations/Animations/A_Seoyoon_'+name for name in ['DwarfIdle','DwarfIdleOne','DwarfIdleTwo','Happy','Bashful']]
for path in paths:
    clip=unreal.load_asset(path)
    gesture='IdleVariations' in path
    assert unreal.LocomotionAnimationEditorLibrary.match_idle_boundaries(clip,idle,gesture,0.55 if gesture else 0.35)
    assert unreal.EditorAssetLibrary.save_loaded_asset(clip,False)

abp=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/ABP_SeoyoonLocomotion')
preserve(abp.get_path_name())
assert unreal.LocomotionAnimationEditorLibrary.configure_idle_return_transitions(abp)
assert unreal.EditorAssetLibrary.save_loaded_asset(abp,False)
for path in unreal.EditorAssetLibrary.list_assets('/Game/Characters/Seoyoon',recursive=True,include_folder=False):
    if '/BS_' not in path:
        continue
    blend_space=unreal.load_asset(path)
    if not isinstance(blend_space,unreal.BlendSpace):
        continue
    preserve(path)
    blend_space.set_editor_property('TargetWeightInterpolationSpeedPerSec',4.0)
    blend_space.set_editor_property('bTargetWeightInterpolationEaseInOut',True)
    assert unreal.EditorAssetLibrary.save_loaded_asset(blend_space,False)
report=json.loads((root/'Docs/Animation/IdleRecovery/before.json').read_text(encoding='utf-8'))
report['before_bones']=report.pop('bones')
for row in report['montages']:
    montage=unreal.load_asset(row['path'])
    preserve(row['path'])
    blend=montage.get_editor_property('blend_out')
    blend.set_editor_property('blend_time',0.35 if '/IdleVariations/' in row['path'] else 0.30)
    blend.set_editor_property('blend_option',unreal.AlphaBlendOption.CUBIC)
    montage.set_editor_property('blend_out',blend)
    montage.set_editor_property('blend_mode_out',unreal.MontageBlendMode.STANDARD)
    assert unreal.EditorAssetLibrary.save_loaded_asset(montage,False)
    row['blend_out']=blend.get_editor_property('blend_time')
    row['curve']='Cubic'
(root/'Docs/Animation/IdleRecovery/applied.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('IDLE_RECOVERY_APPLIED_OK')
runpy.run_path(str(root/'Scripts/verify_idle_recovery.py'),run_name='__main__')
