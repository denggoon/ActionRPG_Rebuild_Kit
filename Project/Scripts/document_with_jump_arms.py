"""위드 점프 팔 연결의 실제 패키지 검수와 구현 원리를 기록한다."""
import hashlib
import json
import shutil
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
FOLDER=ROOT/'Docs/Characters/With/JumpArms'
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
    containers=[p for p in (PACKAGE/'Content/Paks').iterdir() if p.is_file()]
    inputs=[PACKAGE/'Saved/PlayerAppearanceVerification.json',PACKAGE/'Saved/JumpArmFlowVerification.json']
    assert min(p.stat().st_mtime for p in inputs)>max(p.stat().st_mtime for p in [exe]+containers)
    regression,trace=[read(p) for p in inputs]
    assert regression['passed'] and len(regression['checks'])==199 and trace['passed']
    assert read(FOLDER/'asset-verification.json')['passed']
    for variant in range(1,5):
        rows=[r for r in trace['samples'] if r['variant']==variant]
        air=[r for r in rows if r['phase']==29]
        land=[r for r in rows if r['state']=='Landing']
        assert air and land
        assert max(abs(r[k]-58) for r in air for k in ['left_arm','right_arm'])<3
        assert max(land[0]['left_arm'],land[0]['right_arm'])<75
    for name,data in [('runtime-verification.json',trace),('character-regression.json',regression)]:
        (FOLDER/name).write_text(json.dumps(data,ensure_ascii=False,indent=2),encoding='utf-8')
    preview=FOLDER/'Preview';preview.mkdir(exist_ok=True)
    for variant in range(1,5):
        for phase in ['JumpEarly','AirHold','LandingArmsOpen','LandingArmsFold','LandingRecovered']:
            name=f'V{variant}_{phase}.png'
            shutil.copy2(PACKAGE/'Saved/PlayerAppearanceVerification'/name,preview/name)
    execution={'passed':True,'checks':199,'with_variants':4,
               'executable_sha256':hashlib.sha256(exe.read_bytes()).hexdigest(),
               'container_sha256':{p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in containers},
               'conditions':{'fps_limit':60,'render_offscreen':True,'front_three_quarter_view':True},'independent_rebuild_verified':False}
    (FOLDER/'execution.json').write_text(json.dumps(execution,ensure_ascii=False,indent=2),encoding='utf-8')
    (FOLDER/'README.md').write_text('''# 위드 점프 팔 동작 연결

2026-11-06. 위드 3.5·4·4.3·4.5등신의 팔을 상승 중 벌리고 공중에서 유지한 뒤 착지하면서 내려 접는다. 서윤의 모션은 변경하지 않는다.

## 원인과 적용 방식

앞선 점프 보정에서 팔을 대기 자세에 가깝게 섞었지만 착지 클립에는 원래의 팔 벌림이 남아 있었다. 공중에서는 팔을 내리다가 착지 순간에 갑자기 벌리는 불일치가 생겼다. 도약·공중·착지의 팔을 같은 목표 자세로 연결해 해결했다.

JumpStart의 기존 0.18초 동안 양팔을 점차 대각선으로 벌린다. 공중에서는 몸통 아래 수직 방향에서 좌우 약 58도 벌린 상태를 유지하고 팔꿈치는 조금 굽힌다. Landing은 같은 팔 벌림으로 시작하고 약 0.30초 동안 대기 자세까지 내려 접는다. 착지 직후 팔이 더 벌어지는 구간을 추가하지 않는다. 기존 ABP의 착지→대기 블렌딩과 함께 부드럽게 복귀한다.

어깨·위팔·아래팔·손의 회전 키만 바꾼다. 팔 본의 위치·길이·스케일을 늘리지 않는다. 다리·몸통·골반·목·머리의 자세와 빠른 도약·공중 다리 접기·점프 높이·입력·중력·구르기를 유지한다. 손가락 키와 캐릭터 메시·골격도 그대로다.

## 처리 흐름과 기술

1. 기존 RequestJump와 CharacterMovement가 입력과 실제 상승을 처리한다. 이 코드는 변경하지 않는다.
2. 기존 ABP의 JumpStart·Fall·Landing 상태가 각 모션을 선택한다. 별도 실행 중 IK나 상태 전환을 추가하지 않는다.
3. 에디터 Python이 각 체형의 Idle을 기준으로 팔의 자연스러운 회전 축을 읽는다. 쿼터니언으로 위팔·아래팔을 목표 방향에 맞추고 현재 몸통의 회전을 보상해 부모 기준 회전 키로 저장한다.
4. 부드러운 보간으로 상승 때 팔 벌림을 늘리고, 착지 때는 같은 팔 벌림을 줄인다. 반대 부호의 동등 쿼터니언을 정리해 불필요한 큰 회전을 막는다.
5. 기존 애니메이션 재생만으로 화면에 반영된다. 보정 계산은 에셋 제작 때 수행하므로 매 프레임 새 팔 IK 계산을 추가하지 않는다.

## 제작과 검수

- Scripts/Characters/correct_with_jump_arms.py: 위드의 JumpStart/Fall/Landing 12개 에셋에 적용한다. Idle 기준 목표에서 계산하므로 반복 적용해도 누적 회전을 더하지 않는다. 이전 사본은 Saved/WithJumpArmsPrevious에 보관한다.
- 위드 리타깃과 공통 점프 자세 재생성 스크립트에서도 마지막에 configure를 호출한다. 이후 재생성할 때 팔 연결이 사라지지 않도록 한다.
- asset-verification.json: 체형별 41개 시점에서 상승 중 점차 벌림, 공중 유지, 착지 중 계속 회수, 대기 복귀를 검사했다.
- preservation.json: 다리·몸통·시선 관련 12개 본을 각 클립의 25개 시점에서 비교했다. 위치 오차는 0이며 대상 밖 캐릭터 에셋과 점프 물리 소스 704개 파일의 해시를 보존했다.
- runtime-verification.json: 실제 패키지에서 위팔 벌림 각도와 상태를 기록했다. 착지 시작의 팔 벌림이 유지되고 이후 회수되는지 실제 메시에서 확인한다.
- character-regression.json: 서윤·위드·체형 전환·이동·전투·가드·점프·구르기·UI·단축키를 포함한 199개 검사 통과.
- Preview: 상승·공중·착지 시작·팔 회수·대기 복귀 화면. 비동기 화면 캡처이므로 정확한 단일 프레임의 시간으로 해석하지 않는다.

승인한 동작 방향: ![팔 연결 개념 시안](Preview/concept.png)

위드 공중 자세: ![팔을 벌린 공중 자세](Preview/V3_AirHold.png)

착지하며 회수: ![착지하며 팔 회수](Preview/V3_LandingArmsFold.png)

## 문제를 확인하는 순서

현재 프로필이 올바른 JumpStart/Fall/Landing을 쓰는지 확인한다. 착지 첫 팔 각도가 공중보다 더 크게 바뀌지 않는지, 이후 팔이 안쪽으로 회수되는지 각도와 화면을 함께 확인한다. 키 길이와 RateScale을 혼동하지 않고 체형별 도약·착지 속도와 실제 블렌딩도 본다. 다른 골격으로 교체하면 본 이름·부모·좌우 방향과 팔꿈치·손목 축을 다시 확인한다.
''',encoding='utf-8')
    append(ROOT/'Docs/Updates/README.md','## 추가 — 2026.11.06 위드 점프 팔 동작 연결',
           '- 위드 모든 체형에서 상승하며 팔을 벌리고 공중에서 유지한 뒤, 착지하면서 내려 접도록 모션을 연결했습니다.\n- 착지 순간 팔이 갑자기 벌어지던 모습을 보완하고 기존 빠른 도약·공중 다리 접기와 점프 조작감을 유지했습니다.')
    append(ROOT/'Docs/IMPLEMENTATION_PROMPTS.md','## 2026-11-06 위드 점프 팔 연결 요청',
           '점프 중에는 팔을 벌리지 않다가 착지 때 벌리는 부자연스러움을 지적했다. 상승하며 자연스럽게 팔을 벌리고 공중에서 유지한 뒤 착지하면서 접는 시안을 승인하여 구현을 요청했다.')
    append(ROOT/'Docs/Characters/JumpPosture/README.md','## 후속 연결 — 위드 점프 팔',
           '위드의 팔 연결은 ../With/JumpArms/README.md가 최신 사양이다. 다리·몸통·시선은 유지하고 도약·공중·착지 팔만 연결했다. 이 문서의 기존 검증은 이전 빌드 이력이며 새 패키지의 전체 검수는 위드 JumpArms 자료를 함께 확인한다.')
    append(ROOT/'Docs/RebuildKit/RESOURCE_CONTRACTS.md','## 위드 점프 팔 연결 — 2026-11-06',
           'correct_with_jump_arms.py의 configure를 도약·공중·착지·Idle에 적용한다. 기존 점프 자세 베이크 뒤 수행한다. 상승 0.18초에 약 58도까지 벌리고 공중 유지 후 착지 0.30초 동안 회수한다. 다리·몸통·시선과 물리 입력은 유지한다. 교체 골격은 팔의 좌우·축·부모와 손목을 다시 검수한다.')
    append(ROOT/'Docs/RebuildKit/FEATURE_MATRIX.md','## 위드 상승·착지 팔 연결 — 2026-11-06',
           '위드 네 체형에서 상승하며 벌림→공중 유지→착지하며 회수→대기 복귀를 확인한다. 착지 순간에 새로 팔을 벌리지 않으며 공중 다리 접기와 빠른 도약을 유지한다. 실제 메시 각도·화면은 Docs/Characters/With/JumpArms에 보관한다.')
    path=ROOT/'Docs/Explanations/content.json';doc=read(path)
    article={'id':'with-jump-arm-flow','title':'위드의 상승·공중·착지 팔 동작 연결',
             'summary':'상승하며 팔을 벌리고 공중에서 유지한 뒤 착지하며 내려 접는 흐름을 체형별로 베이크한다.',
             'goal':'공중과 착지의 팔 자세가 달라 착지 순간 갑자기 팔이 벌어지는 모습을 없앤다.',
             'status':'구현됨','reviewed':'2026-11-06',
             'steps':[{'title':'기존 입력과 상태 유지','detail':'RequestJump·CharacterMovement·기존 ABP의 JumpStart/Fall/Landing을 그대로 사용한다.'},
                      {'title':'체형별 기준 자세 읽기','detail':'각 Idle에서 팔 회전과 길이를 읽고 기존 몸통·다리의 자세를 보관한다.'},
                      {'title':'팔의 동일 목표 연결','detail':'도약 0.18초에 양팔을 점차 약 58도로 벌리고 공중에서 유지한다. 착지는 같은 팔 각도로 시작해 약 0.30초 동안 대기까지 회수한다.'},
                      {'title':'화면 반영과 검수','detail':'회전 키를 에셋에 미리 저장한다. 실제 패키지에서 팔의 상승·착지 흐름과 기존 기능 199개를 검사한다.'}],
             'modules':[{'file':'Scripts/Characters/correct_with_jump_arms.py','role':'도약·공중·착지의 팔 회전 키 연결과 다리·몸통 보존 검사'},
                        {'file':'Scripts/Characters/verify_with_jump_arms.py','role':'상승 벌림·공중 유지·착지 회수의 각도 및 연속성 검사'},
                        {'file':'Source/MMO/PlayerAppearanceVerificationComponent.cpp','role':'실제 메시의 팔 각도·착지 흐름과 기존 기능 검증'},
                        {'file':'Scripts/Characters/retarget_with_characters.py','role':'모션 재생성 뒤 팔 연결을 다시 적용'}],
             'stack':[{'name':'Unreal Editor Python·Animation Data Controller','role':'체형별 회전 키를 제작 시 저장'},
                      {'name':'쿼터니언·부드러운 보간','role':'팔 방향을 점차 바꾸고 반대 부호의 동등 회전을 정리'},
                      {'name':'기존 Animation Blueprint','role':'공중·착지 상태와 대기 블렌딩 유지'},
                      {'name':'C++ 패키지 검증·스크린샷','role':'실제 메시의 팔 각도와 재생 화면 확인'}],
             'example':'공중 팔 약 58도에서 착지가 시작되며 같은 벌림을 이어받는다. 착지 중 팔 각도는 점차 줄어 Idle의 약 8~10도로 복귀한다. 공중 다리 접기와 실제 점프 높이는 바꾸지 않는다.',
             'cautions':['팔의 회전 키만 바꾸며 다리·몸통·시선과 물리 궤적을 변경하지 않는다.',
                         '새 골격은 본 이름·좌우·부모·팔꿈치·손목 축을 다시 확인한다.',
                         '에셋 각도 검사와 실제 상태 블렌딩·화면 검수를 함께 수행한다.'],
             'debug':['현재 프로필의 모션 에셋과 RateScale을 확인한다.',
                      '공중→착지 첫 팔 각도가 더 커지는지 먼저 확인한다.',
                      '착지 후 팔이 계속 남으면 Landing의 회수 키와 대기 전환을 확인한다.'],
             'checks':['Docs/Characters/With/JumpArms/asset-verification.json','Docs/Characters/With/JumpArms/runtime-verification.json','Docs/Characters/With/JumpArms/character-regression.json'],
             'references':['Docs/Characters/With/JumpArms/README.md','Docs/RebuildKit/RESOURCE_CONTRACTS.md'],
             'history':[{'date':'2026-11-06','change':'위드 4개 체형의 상승·공중·착지 팔 연결과 실제 패키지 검증 추가'}]}
    doc['articles']=[a for a in doc['articles'] if a['id']!=article['id']]+[article]
    doc['updated']='2026-11-06';path.write_text(json.dumps(doc,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print('WITH_JUMP_ARMS_DOCUMENTS_PASS',len(regression['checks']))


if __name__=='__main__':main()
