"""발 접지를 유지하면서 기본 대기의 척추·어깨·머리를 바로 세운다."""
import json
import shutil
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
folder='/Game/Characters/Seoyoon/Locomotion/Animations/'
idle=unreal.load_asset(folder+'A_Seoyoon_Idle')
paths=[folder+'A_Seoyoon_Idle',folder+'A_Seoyoon_Landing']
paths+=['/Game/Characters/Seoyoon/IdleVariations/Animations/A_Seoyoon_'+name for name in ['DwarfIdle','DwarfIdleOne','DwarfIdleTwo','Happy','Bashful']]
for path in paths:
    source=root/'Content'/(path.removeprefix('/Game/')+'.uasset')
    destination=root/'Saved/UprightIdleBackup'/source.relative_to(root/'Content')
    destination.parent.mkdir(parents=True,exist_ok=True)
    if not destination.exists():
        shutil.copy2(source,destination)
assert unreal.LocomotionAnimationEditorLibrary.bake_upright_idle(idle)
settings=unreal.AnimationPostureSettings()
profile=json.loads((root/'Scripts/AnimationProfiles/Seoyoon.json').read_text(encoding='utf-8'))
for field,value in profile['posture'].items():
    words=field.split('_')
    settings.set_editor_property('_'+words[0]+''.join(word.capitalize() for word in words[1:]),value)
assert unreal.AnimationPostureBaker.bake_posture(idle,settings)
assert unreal.EditorAssetLibrary.save_loaded_asset(idle,False)
for path in paths[1:]:
    clip=unreal.load_asset(path)
    assert unreal.LocomotionAnimationEditorLibrary.match_idle_boundaries(clip,idle,'IdleVariations' in path)
    assert unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
print('UPRIGHT_IDLE_APPLIED_OK')
