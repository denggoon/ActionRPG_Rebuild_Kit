"""기존 모션과 연결 설정을 유지하고 데이터 에셋의 타격 전진만 조정한다."""
import json
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
attack_set=unreal.load_asset('/Game/Characters/Seoyoon/Combat/DA_SeoyoonAttacks')
assert attack_set
stages=attack_set.get_editor_property('_stages')
definitions=[(90,.12,.70),(110,.22,.76),(180,.06,.43)]
assert len(stages)==len(definitions)
report=json.loads((root/'Docs/Combat/applied.json').read_text(encoding='utf-8'))
for index,(stage,(distance,start,end)) in enumerate(zip(stages,definitions)):
    stage.set_editor_property('_advanceDistance',distance)
    stage.set_editor_property('_advanceStart',start)
    stage.set_editor_property('_advanceEnd',end)
    # 언리얼 구조체 배열의 조회값은 복사본이므로 수정한 항목을 배열에 다시 넣는다.
    stages[index]=stage
    report['stages'][index]['advance_cm']=distance
    report['stages'][index]['advance_window']=[start,end]
attack_set.set_editor_property('_stages',stages)
for stage,(distance,start,end) in zip(attack_set.get_editor_property('_stages'),definitions):
    assert abs(stage.get_editor_property('_advanceDistance')-distance)<.001
    assert abs(stage.get_editor_property('_advanceStart')-start)<.001
    assert abs(stage.get_editor_property('_advanceEnd')-end)<.001
assert unreal.EditorAssetLibrary.save_loaded_asset(attack_set,False)
(root/'Docs/Combat/applied.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('ATTACK_ADVANCE_TUNED_OK',definitions)
