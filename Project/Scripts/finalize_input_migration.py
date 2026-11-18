"""통과한 패키지 검증을 기록하고 외부 공유용 변경 사항을 누적한다."""
from pathlib import Path
import hashlib
import json

root = Path(__file__).resolve().parents[1]
checks = ['Training','Dodge','Targeting','DirectionalDamage','Quest','QuestRestore','IdleReturn','AmbientNpcs','ConsoleInput','EnhancedInput']
reports = {}
for name in checks:
    path = root / f'Docs/Porting/MainSet14/Verification/{name}Verification.json'
    report = json.loads(path.read_text(encoding='utf-8-sig'))
    assert report['passed'], name
    reports[name] = report
audit = json.loads((root / 'Docs/InputMigration/asset-audit.json').read_text(encoding='utf-8'))
assert audit['passed'] and audit['actions'] == 23 and audit['mappings'] == 29
assert reports['EnhancedInput']['checks'] >= 36
package_log = root / 'Saved/Logs/EnhancedInputFinalWindowsPackage.log'
assert 'BUILD SUCCESSFUL' in package_log.read_text(encoding='utf-8-sig')

def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest().upper()

def append_once(path, heading, body):
    value = path.read_text(encoding='utf-8-sig')
    if heading not in value:
        path.write_text(value.rstrip() + '\n\n' + heading + '\n\n' + body.rstrip() + '\n', encoding='utf-8')

append_once(root / 'Docs/Updates/README.md', '## 개선 — 2026.10.17 플레이어 입력 체계 전환', '''- 기존 이동·카메라·공격·회피·주목·대기 단축키를 Input Action과 Input Mapping Context 방식으로 전환. 기존 키 배치와 이동·전투 수치 유지.
- 일반 플레이와 대기 동작·화면 스타일 등 단축키의 매핑을 분리하고 키 배치를 입력 매핑 에셋에서 관리하도록 정리.
- 콘솔과 텍스트 입력란을 편집하는 동안 게임 조작을 중단하고, 편집 종료 후 조작이 정상 복귀하도록 처리.
- 키보드·HUD 버튼·가상 조이스틱의 기존 기능 연결과 주목 중 점프·퀵스텝 분기 유지.''')
append_once(root / 'Docs/IMPLEMENTATION_PROMPTS.md', '## 2026-10-17 Input Action·Mapping Context 단계적 전환', '''- 단계적 전환 프로세스와 각 단계의 설명을 나열하고 실제로 이행한다.
- 기존 조작 명세 정리, 입력 의도 분리, 액션·매핑 생성, 이동·카메라 및 전투·주목·단축키 교체, 콘솔·텍스트 입력 소유권 정리, 패키지 회귀 검증 순서로 수행한다.
- 기존 게임 기능과 수치는 유지하며 전체 UI 개편·사용자 키 설정 화면·게임패드 지원 추가는 포함하지 않는다.''')
status_path = root / 'Docs/Porting/MainSet14/build-status.json'
status = json.loads(status_path.read_text(encoding='utf-8-sig'))
status.update(package_log=package_log.name, current_package_checks=checks, enhanced_input_actions=23, enhanced_input_mapping_contexts=2, enhanced_input_checks=reports['EnhancedInput']['checks'], deployed_smoke_passed=False)
status_path.write_text(json.dumps(status, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
result = {
    'date': '2026-10-17', 'passed': True, 'completed_stages': 6,
    'actions': 23, 'contexts': 2, 'key_mappings': 29,
    'regression_executable_sha256': digest(root / 'Saved/QuestPackage/Windows/MMO/Binaries/Win64/MMO.exe'),
    'final_executable_sha256': digest(root / 'Saved/InputMigrationFinalPackage/Windows/MMO/Binaries/Win64/MMO.exe'),
    'final_code_cleanup': '최종 패키지의 추가 변경은 const·TObjectPtr 표기 정리와 의뢰 검사의 대기 모션 기대값 5→6 갱신이다. 게임 동작과 쿠킹 에셋은 동일하다.',
    'verification': {name: {'passed': report['passed'], 'checks': report.get('checks'), 'scenarios': len(report.get('scenarios', []))} for name, report in reports.items()},
    'editor_runtime_updated': False,
    'limits': ['실행 중인 에디터 모듈은 이전 코드다. 에디터 종료 후 MMOEditor 타깃을 빌드해야 한다.', '사용자 키 변경 화면과 게임패드 조작은 추가하지 않았다.'],
}
(root / 'Docs/InputMigration/completion.json').write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
print('INPUT_MIGRATION_RECORDS_OK')
