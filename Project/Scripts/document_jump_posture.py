"""실제 자세와 최종 패키지 검사를 확인한 뒤 점프 보정 설명을 갱신한다."""
import hashlib
import json
import shutil
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
FOLDER=ROOT/'Docs/Characters/JumpPosture'
PACKAGE=ROOT/'Saved/WithPlayerPackage/Windows/MMO'


def read(path):
    b=path.read_bytes()
    return json.loads(b.decode('utf-16' if b.startswith(b'\xff\xfe') else 'utf-8-sig'))


def append(path,heading,text):
    if heading not in path.read_text(encoding='utf-8-sig'):
        with path.open('a',encoding='utf-8') as stream:
            stream.write('\n\n'+heading+'\n\n'+text+'\n')


def main():
    exe=PACKAGE/'Binaries/Win64/MMO.exe'
    files=[PACKAGE/'Saved/PlayerAppearanceVerification.json',PACKAGE/'Saved/JumpTimingVerification.json']
    containers=list((PACKAGE/'Content/Paks').glob('*'))
    assert min(p.stat().st_mtime for p in files)>max(p.stat().st_mtime for p in [exe]+containers if p.is_file())
    checks,trace=[read(p) for p in files]
    assert checks['passed'] and len(checks['checks'])==175 and trace['passed']
    assets=read(FOLDER/'asset-verification.json')
    assert assets['passed']
    for variant in range(5):
        for jump in [1,2]:
            samples=[s for s in trace['samples'] if s['variant']==variant and s['jump']==jump]
            assert samples[0]['rise']>0 and samples[0]['elapsed']<.05
            early=[s for s in samples if .04<=s['elapsed']<=.1]
            late=[s for s in samples if s['elapsed']>=.22]
            assert early and min(max(s['left_knee'],s['right_knee']) for s in early)<30
            assert late and all(55<s['left_knee']<125 and 5<s['right_knee']<125 for s in late)
    for name,data in [('character-regression.json',checks),('runtime-verification.json',trace)]:
        (FOLDER/name).write_text(json.dumps(data,ensure_ascii=False,indent=2),encoding='utf-8')
    preview=FOLDER/'Preview'
    preview.mkdir(exist_ok=True)
    for variant in range(5):
        for name in ['JumpEarly','AirHold','DoubleJumpEarly']:
            image=f'V{variant}_{name}.png'
            shutil.copy2(PACKAGE/'Saved/PlayerAppearanceVerification'/image,preview/image)
    execution={'passed':True,'checks':175,'general_and_double_jumps':10,
               'executable_sha256':hashlib.sha256(exe.read_bytes()).hexdigest(),
               'container_sha256':{p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in containers if p.is_file()},
               'conditions':{'fps_limit':60,'render_offscreen':True},'independent_rebuild_verified':False}
    (FOLDER/'execution.json').write_text(json.dumps(execution,ensure_ascii=False,indent=2),encoding='utf-8')
    (FOLDER/'README.md').write_text('''# 점프의 웅크림 자세 개선

2026-11-06. 도약 준비 동작을 빠르게 하되 공중에서는 원본의 다리 접기 자세를 유지한다. 서윤 4.5등신과 위드 3.5·4·4.3·4.5등신에 적용한다.

## 원인과 변경

도약 준비의 웅크림이 상승보다 늦게 재생되던 문제를 고치면서, 공중 다리까지 약 20도로 펴버려 목각인형처럼 보이는 과보정이 있었다. 도약 준비의 웅크림과 공중에서 자연스럽게 다리를 접는 동작은 구분해야 한다. 원본 공중 다리는 서윤 약 113/76도, 위드 약 90/13도의 비대칭 자세이며 이번에 복원했다.

이번에는 원본 리타깃 클립을 다시 베이크한 뒤 도약과 공중 유지의 본 회전을 수정한다. 첫 자세는 약 35도로 가볍게 굽히고 도약 약 0.07초에 약 10도로 빠르게 편다. 약 0.095초부터 원본의 공중 다리 방향·발 방향을 부드럽게 섞어 0.18초에 복원한다. 이때 상체나 골반을 다시 깊게 낮추지 않는다. 몸통의 기울기와 골반의 시각적인 낮아짐도 줄인다. 팔은 기존 점프와 대기 자세를 섞어 균형을 잡고, 목·머리는 바른 대기 시선에 기존 작은 움직임만 남긴다.

다리의 길이·본 스케일·메시·골격은 변경하지 않는다. 골반 높이의 보정은 메시 내부의 시각적인 자세이며 실제 캡슐 위치나 충돌·물리 점프 높이를 바꾸지 않는다. 공중 유지에는 보정한 도약 끝 자세를 복사해 연결의 불일치를 막는다. 착지 클립과 구르기는 유지한다.

## 기술과 처리 흐름

1. RequestJump와 CharacterMovement는 기존 입력·높이·중력으로 캐릭터를 띄운다. 이 코드는 수정하지 않았다.
2. CharacterLocomotionAnimInstance와 기존 ABP가 일반·2단 점프를 감지하고 JumpStart를 재생한다.
3. 에디터 Python으로 미리 베이크한 본 키가 허벅지·정강이의 방향을 맞춘다. 쿼터니언으로 기존 축과 회전을 목표 방향에 맞추고 부모 기준의 회전으로 다시 저장한다. 위치를 늘려 다리를 길게 만드는 방식이 아니다.
4. 부드러운 보간으로 초기 펴기와 원본 공중 다리 접기을 연결한다. 재생 시간은 0.18초를 유지한다.
5. 마지막 자세와 같은 Fall을 유지하고 기존 Landing으로 전환한다. 보정 계산은 에셋 제작 시 수행하므로 매 프레임 새 IK 계산을 추가하지 않는다.

## 재생성

Scripts/Characters/correct_jump_posture.py의 main은 수정 전 리타깃 원본에서 도약·공중 클립을 다시 만들어 보정한다. 같은 결과에 반복 덧칠하지 않는다. 서윤 이동 구성·공중 자세 복구·위드 리타깃 스크립트는 새로 베이크한 클립에 correct_pair를 호출한다. correct_pair만 보정된 클립에 반복 호출하면 팔·시선 혼합이 누적될 수 있으므로 원본 재생성 경로를 사용한다.

## 검수와 자료

- asset-verification.json: 체형 5종의 도약 전 구간·공중 유지 각도, 몸통·시선 범위, 도약 끝과 공중 유지의 주요 본 위치·회전 연결 검사.
- preservation.json: 변경 대상인 JumpStart/Fall 10개 외에 캐릭터 에셋과 점프 물리 소스 706개 파일의 해시 보존.
- runtime-verification.json: 실제 Windows Development 패키지에서 일반·2단 점프 10건의 상승·상태·무릎 굽힘 기록.
- character-regression.json: 실제 메시에서 도약 초반과 도약 초반의 펴기와 공중 다리 접기가 모두 남아 있는지 포함해 기존 기능 175개 검사 통과.
- Preview: 실제 패키지의 도약 초반·공중 유지·2단 점프 화면. 비동기 캡처이므로 정확한 한 프레임의 시간으로 해석하지 않는다.

서윤 공중 자세: ![서윤 공중 자세](Preview/V0_AirHold.png)

위드 공중 자세: ![위드 공중 자세](Preview/V3_AirHold.png)

입력 다음 관측 프레임에 상승하는지와 상태 전환뿐 아니라 실제 화면의 자세도 함께 확인한다. 새 체형·새 모션에는 다시 접지·관절 축·목 시선·공중 자세와 착지 연결을 확인해야 한다. 초기 시안은 동작 방향을 설명하는 그림이며 실제 메시의 의상·물리 반응까지 같은 그림으로 보장하는 것은 아니다.
''',encoding='utf-8')
    append(ROOT/'Docs/Updates/README.md','## 추가 — 2026.11.06 점프 공중 웅크림 보완',
           '- 서윤·위드의 도약과 공중 유지 자세 자체를 보정해, 상승 후에도 깊게 웅크리는 모습을 줄였습니다.\n- 초반에 다리를 빠르게 펴고 공중에서는 무릎을 가볍게 굽히도록 연결했으며 상체·팔·시선도 함께 정리했습니다.\n- 기존 점프 입력 반응·높이·2단 점프·착지·구르기는 유지했습니다.')
    append(ROOT/'Docs/IMPLEMENTATION_PROMPTS.md','## 2026-11-06 점프 웅크림 자세 재수정 요청',
           '속도만 단축한 버전에서도 공중 웅크림이 남는다는 피드백에 따라, 도약 준비 구간과 공중 유지 자세를 실제로 바꾸고 시안처럼 몸을 빠르게 펴도록 수정한다. 입력과 물리 점프 궤적은 유지한다.')
    append(ROOT/'Docs/Characters/JumpTiming/README.md','## 후속 보완 — 속도 단축만으로 부족했던 자세 수정',
           '이 문서는 앞선 속도 단축의 이력이다. 공중 웅크림이 남는 사용자 피드백을 반영하여 JumpStart와 Fall의 자세도 변경했다. 현재 최종 사양과 검수는 ../JumpPosture/README.md를 따른다. 위의 자세 데이터 불변·Fall 불변은 이전 단계에만 해당한다.')
    append(ROOT/'Docs/RebuildKit/RESOURCE_CONTRACTS.md','## 도약·공중 자세 보정 — 2026-11-06',
           '속도 단축만으로는 충분하지 않다. 원본 리타깃에서 JumpStart/Fall을 다시 베이크하고 correct_jump_posture.py의 correct_pair를 한 번 호출한다. 현재 도약 무릎은 약 35→10→20도, Fall은 약 20도이며 몸통·시선·팔을 함께 연결한다. 다리 길이와 메시 스케일 및 물리 입력은 유지한다. 교체 모델에서 축·본 이름·공중 자세·착지를 다시 검수한다.')
    append(ROOT/'Docs/RebuildKit/FEATURE_MATRIX.md','## 점프 자세 보완 — 2026-11-06',
           '도약 속도뿐 아니라 도약 초반의 다리 펴기와 가볍게 굽힌 공중 자세를 유지한다. 실제 메시의 무릎 각도·몸통·시선 및 일반·2단 점프 화면을 확인한다. Docs/Characters/JumpPosture가 최신 검수이며 이전 JumpTiming은 속도 변경 이력이다.')
    path=ROOT/'Docs/Explanations/content.json';doc=read(path)
    article=next(a for a in doc['articles'] if a['id']=='jump-takeoff-timing')
    article['title']='입력 반응을 유지하는 도약과 공중 자세 보정'
    article['summary']='도약 준비는 빠르게 마치고 공중에서는 원본의 다리 접기를 유지한다. 상체와 다리를 구분해 검사한다.'
    article['goal']='즉시 상승하는 입력 반응을 유지하면서 도약·공중 자세가 시각적으로 늦게 따라오는 문제를 줄인다.'
    article['steps']=[
        {'title':'기존 입력·상승 유지','detail':'RequestJump·CharacterMovement의 입력·높이·중력·2단 점프 처리는 변경하지 않는다.'},
        {'title':'제작 시 자세 보정','detail':'원본 리타깃을 다시 베이크하고 허벅지·정강이 회전으로 초반 무릎을 약 35→10도로 펴고 이후 원본 공중 자세로 부드럽게 접는다. 다리 길이는 유지하고 몸통·골반·팔·시선을 함께 정리한다.'},
        {'title':'빠른 도약과 공중 연결','detail':'0.18초 도약을 유지하고 보정한 마지막 자세를 Fall에 복사한다. 원본의 공중 다리 접기를 복원하되 상체를 뒤늦게 웅크리지 않는다.'},
        {'title':'실제 자세와 기존 기능 검사','detail':'에셋 전 구간과 실제 메시의 무릎 각도를 확인하고 일반·2단 점프 10건 및 기존 기능 175개를 패키지에서 검사한다.'}]
    article['modules'].insert(0,{'file':'Scripts/Characters/correct_jump_posture.py','role':'원본에서 재생성하고 도약·공중의 다리·몸통·팔·시선 키를 보정'})
    article['modules'].insert(1,{'file':'Scripts/Characters/verify_jump_posture.py','role':'전 구간 자세 범위와 도약 끝·공중 자세의 연결 오차 검사'})
    article['stack'].append({'name':'에디터 Python·쿼터니언·부드러운 보간','role':'부모 기준의 본 회전 키를 미리 저장하여 실행 중 보정 계산 추가 없이 자세 변경'})
    article['example']='도약 약 0.08초에는 무릎을 약 10도로 빠르게 펴고 이후 서윤 약 113/76도, 위드 약 90/13도의 원본 공중 다리 접기로 연결한다. 공중에서 몸 전체를 곧게 세운 대기처럼 보이게 하지 않는다.'
    article['cautions']=['앞선 공중 무릎 약 20도 보정은 과도하게 뻣뻣해 사용자 피드백에 따라 철회했다. 도약 준비와 공중 다리 접기를 구분한다.',
                         'correct_pair는 새로 베이크한 원본에 한 번 적용한다. main은 원본 재생성부터 수행한다.',
                         '골반의 메시 내부 보정과 실제 캡슐 높이·물리 상승은 구분한다.',
                         '교체 모델에서는 본 축·길이·시선·접지·착지를 다시 검사한다.']
    article['debug']=['재생 시간 검사만 통과했다고 자세까지 맞다고 판단하지 않는다.',
                      'JumpStart 전 구간과 Fall의 양 무릎·몸통·시선을 측정하고 패키지 재생 화면을 확인한다.',
                      '착지나 구르기에 문제가 있다면 해당 원본이 수정 대상에 포함됐는지 보존 해시부터 확인한다.']
    article['checks']=['Docs/Characters/JumpPosture/asset-verification.json','Docs/Characters/JumpPosture/runtime-verification.json','Docs/Characters/JumpPosture/character-regression.json']
    article['references']=['Docs/Characters/JumpPosture/README.md','Docs/Characters/JumpTiming/README.md','Docs/RebuildKit/RESOURCE_CONTRACTS.md']
    article['history'].append({'date':'2026-11-06','change':'속도 단축 이후 남은 공중 웅크림을 실제 자세 보정과 175개 패키지 검사로 보완'})
    doc['updated']='2026-11-06';path.write_text(json.dumps(doc,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    append(ROOT/'Docs/Updates/README.md','## 추가 — 2026.11.06 점프 공중 다리 접기 복원',
           '- 도약 초반에는 몸을 빠르게 펴고 공중에서는 원본 점프의 자연스러운 다리 접기를 유지하도록 수정했습니다.\n- 앞선 수정에서 공중 다리를 과도하게 펴 뻣뻣해 보이던 모습을 보완했습니다. 점프 입력 반응·높이와 착지·구르기는 유지합니다.')
    append(ROOT/'Docs/IMPLEMENTATION_PROMPTS.md','## 2026-11-06 공중 다리 접기 복원 요청',
           '공중에서 목각인형처럼 다리를 펴고 떠 있는 결과를 지적했다. 도약 준비 동작은 빠르게 처리하되 공중에서는 다리가 접힌 자연스러운 점프 자세가 남도록 수정한다.')
    append(ROOT/'Docs/RebuildKit/RESOURCE_CONTRACTS.md','## 공중 다리 접기 복원 — 2026-11-06',
           '앞선 공중 무릎 약 20도 보정은 폐기한다. 도약 약 0.07초까지 빠르게 펴고 0.095~0.18초에 원본 공중 자세의 허벅지·정강이·발·발끝 방향으로 이어간다. 상체·골반을 다시 웅크리지 않는다. 새 원본 모션의 공중 자세에 맞춰 재검수한다.')
    append(ROOT/'Docs/RebuildKit/FEATURE_MATRIX.md','## 공중 자세의 최종 기준 — 2026-11-06',
           '도약 준비의 빠른 펴기와 공중 다리 접기를 함께 보존한다. 공중에서 다리를 거의 편 대기처럼 보이는 상태는 합격으로 간주하지 않는다. 원본 모션의 비대칭 다리 접기와 발 방향을 복원한다.')
    append(FOLDER/'README.md','## 수정 이력: 공중 다리 펴기 과보정 철회',
           '처음에는 속도만 단축했고, 다음에는 공중 다리까지 약 20도로 펴서 부자연스러웠다. 사용자 피드백으로 공중의 원본 다리 접기를 복원했다. 현재 본문의 설명과 검수 자료가 이 최종 상태다.')
    article['history'].append({'date':'2026-11-06','change':'공중 20도 펴기 과보정을 철회하고 빠른 도약 이후 원본 공중 다리 접기와 발 방향을 복원'})
    article['modules']=list({m['file']:m for m in article['modules']}.values())
    article['history']=list({(h['date'],h['change']):h for h in article['history']}.values())
    path.write_text(json.dumps(doc,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print('JUMP_POSTURE_DOCUMENTS_PASS',len(checks['checks']))


if __name__=='__main__':main()
