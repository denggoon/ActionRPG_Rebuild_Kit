"""성공한 패키지 검사 결과를 점프 모션 문서에 반영한다."""
import json
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PACKAGE = ROOT / 'Saved/WithPlayerPackage/Windows/MMO'
FOLDER = ROOT / 'Docs/Characters/JumpTiming'


def read(path):
    data = path.read_bytes()
    return json.loads(data.decode('utf-16' if data.startswith(b'\xff\xfe') else 'utf-8-sig'))


def append(path, heading, text):
    if heading not in path.read_text(encoding='utf-8-sig'):
        with path.open('a', encoding='utf-8') as stream:
            stream.write('\n\n' + heading + '\n\n' + text + '\n')


def main():
    regression_path = PACKAGE / 'Saved/PlayerAppearanceVerification.json'
    trace_path = PACKAGE / 'Saved/JumpTimingVerification.json'
    assert min(regression_path.stat().st_mtime, trace_path.stat().st_mtime) > (PACKAGE / 'Binaries/Win64/MMO.exe').stat().st_mtime
    regression = read(regression_path)
    trace = read(trace_path)
    assert regression['passed'] and len(regression['checks']) == 160 and trace['passed']
    summary = []
    for variant in range(5):
        for jump in [1, 2]:
            rows = [r for r in trace['samples'] if r['variant'] == variant and r['jump'] == jump]
            assert rows and rows[0]['elapsed'] < .05 and rows[0]['rise'] > 0
            fall = next(r for r in rows if r['state'] == 'Fall')
            assert .12 < fall['elapsed'] < .25 and fall['vertical_speed'] > 0
            summary.append({'variant': variant, 'jump': jump, 'first_rise_seconds': rows[0]['elapsed'],
                            'first_air_hold_seconds': fall['elapsed']})
    for name, data in [('runtime-verification.json', trace), ('character-regression.json', regression)]:
        (FOLDER / name).write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding='utf-8')
    (FOLDER / 'timing-summary.json').write_text(json.dumps(summary, ensure_ascii=False, indent=2), encoding='utf-8')
    images = FOLDER / 'Preview'
    images.mkdir(exist_ok=True)
    for variant in range(5):
        for phase in ['JumpEarly', 'DoubleJumpEarly']:
            name = f'V{variant}_{phase}.png'
            shutil.copy2(PACKAGE / 'Saved/PlayerAppearanceVerification' / name, images / name)
    (FOLDER / 'README.md').write_text('''# 도약 초반 재생 시간 개선

2026-11-06. 서윤 4.5등신과 위드 3.5·4·4.3·4.5등신의 도약 초반을 빠르게 재생한다. 구르기는 변경하지 않는다.

## 원인과 적용 범위

CharacterMovement는 입력을 받은 다음 이동 프레임부터 캐릭터를 띄우지만 JumpStart는 약 0.383초 동안 웅크림과 몸 펴기를 재생했다. 물리 상승보다 시각적 도약이 늦게 따라오는 문제였다. 입력을 지연시키지 않고 JumpStart의 RateScale만 약 2.12963으로 설정하여 도약 클립의 실재생 시간을 0.18초로 압축했다. 원본 키·골격·메시·기준 자세는 변경하지 않는다.

Fall과 Landing의 속도·자세 및 기존 상태 전환은 유지한다. JumpStart의 마지막 자세와 Fall의 시작 자세도 기존 연결을 그대로 쓴다. 애니메이션 전체나 캐릭터의 시간 배율은 변경하지 않는다. 점프 높이·중력·공중 이동·2단 점프 입력·수면 효과의 동작 이벤트도 변경하지 않는다.

## 재생성과 검사

Scripts/Characters/retime_jump_start.py는 현재 길이를 목표 시간으로 나눠 RateScale을 설정한다. 기존 값에 곱하지 않으므로 반복 적용해도 가속이 누적되지 않는다. 서윤 모션 구성·공중 자세 복구·위드 리타깃 생성 스크립트에서도 이 설정 함수를 호출한다. 새 서윤 체형을 추가할 때도 해당 체형의 JumpStart에 적용하고 연결을 다시 검사한다.

- asset-verification.json: 도약 에셋 5개의 속도 변경, 13개 시점의 골반·머리·양발 좌표 불변, 수정 대상 밖 711개 파일의 해시 유지.
- runtime-verification.json 및 timing-summary.json: Windows Development 실제 패키지에서 60프레임 상한으로 일반·2단 점프 10건을 기록했다. 첫 관측 프레임 약 0.0167초에 상승하며 약 0.183~0.194초에 공중 유지 상태로 연결됐다. 타이머 표본은 입력 지연의 정밀 계측값이 아니다.
- character-regression.json: 캐릭터·체형·이동·기본 공격·가드·킥·점프·구르기·선택 UI·단축키 160개 검사 통과.
- Preview: 실제 패키지의 일반·2단 점프 초반 캡처. 비동기 화면 캡처이므로 파일의 자세는 정확히 0.12초라고 단정하지 않는다.

## 문제를 확인하는 순서

먼저 현재 캐릭터 ABP의 JumpStart가 올바른 에셋을 참조하는지 확인한다. 이어서 RateScale과 길이/RateScale을 확인하고, 입력 직후 상승 속도와 JumpStart→Fall 상태 시간을 비교한다. 입력을 기다리게 하거나 JumpZVelocity를 줄여 시각적인 지연을 숨기지 않는다. 사용자 화면의 자연스러움은 체형·이동 방향·카메라 각도별로 추가 피드백을 받을 수 있다.
''', encoding='utf-8')
    append(ROOT / 'Docs/Updates/README.md', '## 추가 — 2026.11.06 점프 도약 모션 개선',
           '- 서윤과 위드의 모든 현재 체형에서 웅크렸다 몸을 펴는 도약 모션을 빠르게 조정했습니다.\n- 점프 입력 반응·높이·2단 점프와 공중·착지 모션을 유지했습니다. 구르기는 변경하지 않았습니다.')
    append(ROOT / 'Docs/IMPLEMENTATION_PROMPTS.md', '## 2026-11-06 점프 도약 초반 개선 요청',
           '구르기는 유지하고 서윤·위드 모두 웅크렸다 점프하는 모션이 물리 상승에 뒤늦게 따라오는 현상을 개선한다. 입력 반응은 유지하고 도약 초반만 빠르게 재생하는 시안을 승인하여 구현을 요청했다.')
    append(ROOT / 'Docs/RebuildKit/RESOURCE_CONTRACTS.md', '## 도약 클립 속도 — 2026-11-06',
           '현재 5개 플레이어 프로필의 JumpStart는 자세 키를 보존하고 RateScale=클립 길이/0.18로 설정한다. Fall·Landing과 물리 점프 값은 유지한다. 생성 시 Scripts/Characters/retime_jump_start.py의 configure를 호출한다. 새 모델에서는 실제 상태 전환·접지·일반/2단 점프를 다시 검사한다. 목업의 동작 외형이 원본과 같다고 간주하지 않는다.')
    append(ROOT / 'Docs/RebuildKit/FEATURE_MATRIX.md', '## 도약 초반 개선 — 2026-11-06',
           '일반·2단 점프 입력 직후 상승하며 도약 초반 클립을 0.18초로 재생한다. 공중 유지·착지·구르기 및 물리 궤적은 유지한다. Docs/Characters/JumpTiming의 에셋·패키지 검사와 실제 리소스 연결을 구분해 확인한다.')
    path = ROOT / 'Docs/Explanations/content.json'
    doc = read(path)
    article = {
        'id': 'jump-takeoff-timing', 'title': '입력 반응을 유지하는 도약 모션 가속',
        'summary': '물리 상승은 그대로 두고 JumpStart의 시각적 도약만 0.18초로 압축한다.',
        'goal': '공중에 뜬 뒤에야 몸을 펴는 인상을 줄이고 기존 조작감을 유지한다.',
        'status': '구현됨', 'reviewed': '2026-11-06',
        'steps': [
            {'title': '입력과 실제 상승', 'detail': 'RequestJump가 기존 높이로 JumpZVelocity를 계산하고 CharacterMovement의 Jump를 호출한다. 이 경로는 수정하지 않았다.'},
            {'title': '도약 상태 진입', 'detail': 'CharacterLocomotionAnimInstance가 상승과 점프 횟수를 읽고 _jumpTriggered를 전달한다. 첫 점프와 공중 2단 점프 모두 JumpStart에 진입한다.'},
            {'title': '도약만 가속', 'detail': '도약 클립 길이 약 0.3833초를 목표 0.18초로 나눈 약 2.12963을 RateScale에 설정한다. 키 자체는 동일하고 재생 시간만 줄인다.'},
            {'title': '기존 공중·착지 연결', 'detail': 'ABP의 기존 자동 전환과 블렌딩으로 Fall에 연결한다. Fall·Landing 재생 속도와 CharacterMovement의 궤적은 유지한다.'}],
        'modules': [
            {'file': 'Scripts/Characters/retime_jump_start.py', 'role': '도약 5종 속도 설정, 재실행 중복 방지, 자세 및 수정 범위 검사'},
            {'file': 'Source/MMO/TestLevelCharacter.cpp', 'role': '변경하지 않은 입력·물리 점프 처리'},
            {'file': 'Source/MMO/CharacterLocomotionAnimInstance.cpp', 'role': '변경하지 않은 일반·2단 점프 상태 감지'},
            {'file': 'Source/MMO/PlayerAppearanceVerificationComponent.cpp', 'role': '실제 패키지의 상승·상태 연결·기존 기능 검사'}],
        'stack': [
            {'name': 'AnimSequence RateScale', 'role': '도약 에셋 한 종류만 가속하여 다른 모션에 영향 없이 적용'},
            {'name': 'Animation Blueprint 상태 머신', 'role': '기존 JumpStart·Fall·Landing 및 블렌딩 유지'},
            {'name': 'CharacterMovement', 'role': '모션 시간과 독립적으로 실제 상승·중력·공중 이동 처리'},
            {'name': 'Unreal Editor Python·C++ 패키지 검사', 'role': '에셋 수정 자동화와 실제 실행 결과 검증'}],
        'example': '입력 다음 관측 프레임 약 0.0167초에 상승했고 약 0.183~0.194초에 Fall로 연결됐다. 타이머 표본과 비동기 캡처이므로 정확한 입력 지연이나 한 장면의 시간을 보장하는 수치는 아니다.',
        'cautions': ['도약을 빠르게 하려고 캐릭터 시간 배율이나 중력·높이를 변경하지 않는다.', '향후 서윤의 추가 체형과 교체 모션에도 속도 설정 및 상태 연결 검사가 필요하다.', '이전 원본 에셋 사본은 Saved/JumpTimingPrevious에 보관한다.'],
        'debug': ['현재 프로필의 ABP가 참조하는 JumpStart와 RateScale부터 확인한다.', '도약 재생 시간은 길이/RateScale로 계산한다.', '일반·2단 점프 모두 상승 중 Fall로 연결되는지 확인한다.'],
        'checks': ['Docs/Characters/JumpTiming/asset-verification.json', 'Docs/Characters/JumpTiming/runtime-verification.json', 'Docs/Characters/JumpTiming/character-regression.json'],
        'references': ['Docs/Characters/JumpTiming/README.md', 'Docs/RebuildKit/RESOURCE_CONTRACTS.md'],
        'history': [{'date': '2026-11-06', 'change': '도약 5종의 0.18초 재생과 실제 패키지 일반·2단 점프 검증 기록'}]
    }
    doc['articles'] = [a for a in doc['articles'] if a['id'] != article['id']] + [article]
    doc['updated'] = '2026-11-06'
    path.write_text(json.dumps(doc, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print('JUMP_TIMING_DOCUMENTS_PASS', len(regression['checks']), len(summary))


if __name__ == '__main__':
    main()
