"""검증된 킥 강조·발 이펙트의 기록과 구현 설명을 누적한다."""
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1]
report = root / 'Docs/Combat/KickEffects/Verification'
result = json.loads((report / 'results.json').read_text(encoding='utf-8-sig'))
receipt = json.loads((report / 'execution.json').read_text(encoding='utf-8-sig'))
motion = json.loads((report / 'motion.json').read_text(encoding='utf-8-sig'))
assert result['passed'] and receipt['passed']

def append_once(path, heading, text):
    previous = path.read_text(encoding='utf-8')
    if heading not in previous:
        path.write_text(previous.rstrip() + '\n\n' + heading + '\n\n' + text.strip() + '\n', encoding='utf-8')

append_once(root / 'Docs/Updates/README.md', '## 개선 — 2026.10.29 옆차기 강조와 킥 궤적', '''
- 2타 옆차기는 기존의 빠른 발동을 유지하면서 발을 뻗은 구간을 약 0.14초 더 강조하고 회수하도록 조정했습니다.
- 1타 돌려차기에는 발을 따라가는 곡선 바람 궤적, 2타 옆차기에는 발끝 방향으로 짧게 뻗는 직선 바람을 추가했습니다.
- 발 타격의 피해량·타별 중복 방지와 가드 중 대검 양손 그립을 유지합니다. 효과는 타격 판정과 분리되며 짧게 사라집니다.
''')
append_once(root / 'Docs/IMPLEMENTATION_PROMPTS.md', '## 2026-10-29 옆차기 강조·킥 이펙트 시안 구현', '''
- 2타의 빠른 발동은 유지하고, 발을 완전히 뻗은 자세가 회수 전에 조금 더 남도록 합니다.
- 승인한 시안처럼 1타 돌려차기에 곡선 궤적, 2타의 찌르는 옆차기에 짧은 직선 이펙트를 추가합니다.
- 모션·그립·타격을 실제 패키지에서 확인하고, 구현 원리와 사용 기술을 설명 문서에 추가합니다.
''')

path = root / 'Docs/Explanations/content.json'
data = json.loads(path.read_text(encoding='utf-8'))
data['updated'] = '2026-10-29'
article = next(a for a in data['articles'] if a['id'] == 'directional-guard')
article['reviewed'] = '2026-10-29'
title = '옆차기 강조와 두 종류의 발 궤적'
detail = ('2타 진행도 0.46을 중심으로 0.42~0.50 구간을 코사인 가중치로 느리게 재생해 약 0.14초를 추가한다. '
          '준비·회수 구간은 기존 속도를 유지하고 완전히 멈추지 않는다. FrameKickPlayRate는 작은 시간 간격으로 적분해 낮은 프레임에서도 구간을 보존한다. '
          'CombatEffectsComponent는 본 갱신 뒤 실제 발 위치를 읽는다. 오른발의 시간순 표본은 곡선 띠로 연결하고, 왼발은 골반에서 발로 향하는 수평 방향에 직선 바람을 한 번 만든다. '
          '기존 양면 가산 발광 재질과 ProceduralMeshComponent의 구역 4를 사용한다. 궤적 표본은 최대 18개·수명 0.13초이고, 직선 효과는 0.16초 뒤 끝난다. '
          '마지막 구역을 비운 뒤 대기 중에는 메시를 다시 생성하지 않는다. 이 메시에는 충돌·그림자·피해 판정이 없다.')
entry = next((s for s in article['steps'] if s['title'] == title), None)
if entry:
    entry['detail'] = detail
else:
    article['steps'].append({'title': title, 'detail': detail})
for file, role in [
    ('Source/MMO/CombatEffectsComponent.cpp', '킥 단계와 실제 발 위치에서 곡선 띠·직선 바람을 만들고 수명과 표본 수를 제한한다.'),
    ('Scripts/tune_kick_extension.py', '기존 속도값은 유지하면서 2타의 강조 시간·중심·폭만 데이터 에셋에 저장한다.')]:
    if not any(m['file'] == file for m in article['modules']):
        article['modules'].append({'file': file, 'role': role})
tech = '코사인 시간 재매핑·ProceduralMeshComponent·정점 색 가산 발광'
if not any(s['name'] == tech for s in article['stack']):
    article['stack'].append({'name': tech, 'role': '추가 모션 파일이나 광원 없이 뻗은 자세의 강조 시간과 실제 발 궤적을 표현한다.'})
article['example'] += '' if '강조 시간 실측' in article['example'] else (
    f" 강조 시간 실측: 고정 {receipt['frame_rate_limit']}fps 검사에서 2타 준비 {motion['launch_seconds']:.3f}초, "
    f"진행도 0.42~0.50 구간 {motion['extension_seconds']:.3f}초, 유지 입력 콤보 {result['held_combo_seconds']:.3f}초다. "
    '화면 캡처의 저장 부하가 게임 시간에 섞이지 않도록 고정 시간 간격 검사를 사용했다.')
for caution in [
    '발 이펙트에는 별도 타격 판정이 없다. 모션 강조로 해당 구간의 실제 판정 시간은 길어지지만 타별 중복 피해는 계속 막는다.',
    '현재 효과의 구간과 강조 중심은 승인한 두 킥 모션에 맞춘 값이다. 모션을 교체하면 발 본과 진행도를 다시 맞춰야 한다.'
]:
    if caution not in article['cautions']:
        article['cautions'].append(caution)
article['debug'].append('킥 효과는 가드 단계 → 실제 발·골반 월드 위치 → 재질 준비 → 절차 메시 구역 4 → 수명 종료 순서로 확인한다.') if not any('절차 메시 구역 4' in s for s in article['debug']) else None
for ref in ['Docs/Combat/KickEffects/README.md', 'Docs/Combat/KickEffects/settings.json']:
    if ref not in article['references']:
        article['references'].append(ref)
for check in ['Docs/Combat/KickEffects/Verification/results.json', 'Docs/Combat/KickEffects/Verification/execution.json', 'Docs/Combat/KickEffects/Verification/motion.json']:
    if check not in article['checks']:
        article['checks'].append(check)
change = '옆차기 강조 시간과 돌려차기 곡선·옆차기 직선 발 이펙트를 구현하고 쿠킹 패키지에서 확인했다.'
if not any(h['change'] == change for h in article['history']):
    article['history'].append({'date': '2026-10-29', 'change': change})
path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
print('킥 강조·이펙트 문서 갱신 완료')
