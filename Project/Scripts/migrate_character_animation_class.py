"""공통 AnimInstance 이름 변경 후 기존 ABP와 캐릭터의 연결을 검증·저장한다."""
import json
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve()
profile=json.loads((root/'Scripts/AnimationProfiles/Seoyoon.json').read_text(encoding='utf-8'))
expected=unreal.load_class(None,profile['anim_instance_class'])
assert expected and expected.get_path_name()=='/Script/MMO.CharacterLocomotionAnimInstance'
abp=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/'+profile['blueprint_name'])
assert isinstance(unreal.get_default_object(abp.generated_class()),unreal.CharacterLocomotionAnimInstance)
unreal.BlueprintEditorLibrary.compile_blueprint(abp)
assert unreal.EditorAssetLibrary.save_loaded_asset(abp,only_if_is_dirty=False)
pawn=unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
defaults=unreal.get_default_object(pawn.generated_class())
defaults.mesh.set_anim_instance_class(abp.generated_class())
unreal.BlueprintEditorLibrary.compile_blueprint(pawn)
assert unreal.EditorAssetLibrary.save_loaded_asset(pawn,only_if_is_dirty=False)
assert isinstance(unreal.get_default_object(abp.generated_class()),unreal.CharacterLocomotionAnimInstance)
report={'native_class':expected.get_path_name(),'abp_class':abp.generated_class().get_path_name(),'profile':str(root/'Scripts/AnimationProfiles/Seoyoon.json'),'passed':True,'method':'기존 ABP의 클래스 참조가 새 공통 클래스에 연결되는지 검증하고 ABP와 캐릭터 BP를 저장'}
(root/'Docs/Porting/SeoyoonLocomotion/character-naming-verification.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('CHARACTER_NAMING_VERIFIED')
