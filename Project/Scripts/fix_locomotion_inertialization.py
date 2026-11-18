"""기존 상태·전환을 유지하면서 관성 블렌딩 노드를 연결하고 저장한다."""
import json
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve()
path='/Game/Characters/Seoyoon/Locomotion/ABP_SeoyoonLocomotion'
blueprint=unreal.load_asset(path)
first=unreal.LocomotionAnimationEditorLibrary.ensure_inertialization_node(blueprint)
assert first
second=unreal.LocomotionAnimationEditorLibrary.ensure_inertialization_node(blueprint)
assert second
assert blueprint.generated_class()
assert unreal.EditorAssetLibrary.save_loaded_asset(blueprint)
report={'first_call':first,'second_call':second,'passed':True,'method':'최종 포즈 입력을 검사하는 복구 함수를 두 번 호출하고 컴파일·저장 성공을 확인'}
(root/'Docs/Porting/SeoyoonLocomotion/inertialization-fix.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('INERTIALIZATION_FIX_OK')
