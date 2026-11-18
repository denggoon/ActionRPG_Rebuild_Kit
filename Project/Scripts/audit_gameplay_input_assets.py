"""저장된 키 이름과 매핑을 엔진 직렬화 결과로 확인한다."""
import unreal
import json
from pathlib import Path
root = Path(unreal.Paths.project_dir())
expected = json.loads((root / 'Docs/InputMigration/assets.json').read_text(encoding='utf-8'))
actual = []
k = unreal.Key()
r = k.import_text('W')
print('KEY_AUDIT', k.export_text(), str(r), type(r))
for name in ['IMC_Gameplay','IMC_Development']:
    context = unreal.load_asset('/Game/Input/' + name)
    for mapping in context.get_editor_property('default_key_mappings').mappings:
        print('MAPPING_AUDIT', name, mapping.action.get_name(), mapping.key.export_text())
        actual.append((mapping.action.get_path_name(), mapping.key.export_text()))
reference = [(item['action'], key) for item in expected for key in item['keys']]
passed = sorted(actual) == sorted(reference)
(root / 'Docs/InputMigration/asset-audit.json').write_text(json.dumps({'passed': passed, 'actions': len(expected), 'mappings': len(actual), 'actual': actual}, ensure_ascii=False, indent=2), encoding='utf-8')
assert passed, '저장된 매핑이 현재 조작 명세와 다름'
