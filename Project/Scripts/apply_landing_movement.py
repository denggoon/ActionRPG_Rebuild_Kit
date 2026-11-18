"""착지 취소 전환만 기존 ABP에 추가한다."""
import unreal
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
path='/Game/Characters/Seoyoon/Locomotion/ABP_SeoyoonLocomotion'
asset=unreal.load_asset(path)
backup=root/'Saved/Backups/LandingMovement_20261007'
backup.mkdir(parents=True,exist_ok=True)
import shutil
source=root/'Content/Characters/Seoyoon/Locomotion/ABP_SeoyoonLocomotion.uasset'
if not (backup/source.name).exists():shutil.copy2(source,backup/source.name)
assert unreal.LocomotionAnimationEditorLibrary.ensure_landing_movement_transition(asset)
assert unreal.EditorAssetLibrary.save_loaded_asset(asset,False)
unreal.log('LANDING_MOVEMENT_TRANSITION_APPLIED')
