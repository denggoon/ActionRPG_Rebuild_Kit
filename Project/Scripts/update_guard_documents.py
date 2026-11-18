from pathlib import Path
import json
root=Path('.')
readme='''# 방향 고정 가드와 킥 콤보

2026-10-28 구현. 제공된 6개 Great Sword FBX를 PC 골격에 리타게팅했다. 원본 FBX·PC 메시·UV·골격 비율은 바꾸지 않았다.

## 조작

- 마우스 측면 앞 버튼을 누르면 Blocking으로 진입하고 누르는 동안 Blocking Idle을 유지한다. 뒤쪽 측면 버튼의 구르기는 그대로다.
- W/S/A/D와 조이스틱은 가드 시작 방향의 전후좌우로 이동한다. 카메라와 주목 대상이 바뀌어도 가드 방향은 유지한다.
- 가드 중 공격하면 오른발 Kick이 나온다. 추가 입력이나 공격 유지로 왼발 Side Kick까지 연결한다. 한 번 짧게 누르면 1타로 끝난다.
- 종료 후 일반 이동/대기로 돌아온다. 가드를 다시 쓰려면 앞쪽 측면 버튼을 놓았다가 누른다. 같은 공격 유지가 검 콤보로 이어지지 않는다.
- 회피·점프·UI 조작·포커스 이탈·방어하지 못한 피격·사망은 가드를 정리한다. 킥 중에는 방어하지 않는다.
- F1 마우스 안내에도 앞쪽 측면 가드와 가드 중 킥을 표시한다.

## 처리 흐름과 기술

1. Enhanced Input의 IA_Guard를 IMC_Gameplay의 ThumbMouseButton2에 연결한다. 기존 입력 배열의 끝에 추가해 다른 액션 번호를 유지한다.
2. CharacterGuardComponent가 진입 시간, 저장한 수평 방향, 킥 단계, 입력 소비 상태를 소유한다. CharacterCombatComponent의 공격 요청을 가드가 소유할 때만 킥으로 보낸다.
3. CharacterMovement는 가드 방향에 이동 입력을 투영한다. 대각선은 정규화하고 기존 WadingMovement의 감속을 한 번 곱한다.
4. 기존 IK Retargeter로 모션을 변환하고 루트의 수평 이동만 제거한다. 진입 모션은 원래 골반 높이를 유지하며, 유지/이동은 BlendSpace 하체에 Layered Blend per Bone으로 Spine02 이상을 얹는다. 반대 횡이동은 Mirror Data Table로 하체를 뒤집는다. 후진 하체는 기존 주목 후진 클립을 재사용한다.
5. 킥은 기존 DefaultSlot에서 전신 Montage로 재생한다. 가드 레이어를 끄고 원래 몸통·골반 회전을 살린다. WeaponPresentation은 가드와 킥 동안 기존 양손 그립으로 검을 표시하고 검 궤적은 켜지 않는다.
6. 타격 구간에 오른발/왼발의 이전·현재 위치를 구형 Sweep으로 연결한다. 매 타격의 대상 집합으로 중복을 막는다. Kick 출처로 체력에 전달하므로 일반 검날 판정·검 콤보 의뢰 이벤트와 구분된다.
7. CombatHealthComponent가 체력을 빼기 전에 저장한 가드 정면과 공격 출처의 내적을 검사한다. 방어 성공은 별도 이벤트로 알리고 실제 피해 이벤트는 체력이 줄 때만 보낸다. 완전 방어도 접촉 성공으로 반환한다.
8. 발 접촉 Notify와 킥 WaterAction Notify를 기존 수면 접촉 경로로 보낸다. 새 물 효과나 수중 속도 규칙을 중복 생성하지 않는다.

## 조정 자료

`/Game/Combat/Guard/DA_CharacterGuard`에서 다음 값을 편집한다. 카메라·그래픽 설정에는 넣지 않는다.

| 값 | 초기값 | 의미 |
|---|---:|---|
| halfAngle | 60도 | 정면 좌우 각각의 방어 범위 |
| damageReduction | 0.7 | 방어한 피해의 70% 감소 |
| activationTime | 0.18초 | 진입 뒤 방어가 유효해지는 시점 |
| entryDuration | 0.5초 | 원본 진입에서 유지 자세로 전환하는 시점 |
| movementSpeed | 105cm/s | 메시 배율 적용 전 가드 이동 속도 |
| footRadius | 14cm | 메시 배율 적용 전 발 Sweep 반경 |
| kicks | 2단계 | 몽타주·발 뼈·피해·타격/예약 구간 |

초기 피해는 24/32다. 확정 밸런스가 아니며 자료에서 조정한다. 지면 충격파와 방어 불가 공격은 감소시키지 않는다. 별도 적 AI·패리·스태미나·네트워크 복제는 추가하지 않았다. 후진은 새 대검 후진 원본이 없어 기존 하체를 쓴다.

## 코드 읽는 순서

GameplayInputBindings → TestLevelCharacter → CharacterGuardComponent → CharacterLocomotionAnimInstance → GuardAnimationEditorLibrary → CombatHealthComponent 순으로 읽는다. 실제 에셋 생성은 Scripts/prepare_character_guard.py를 따른다. 모션 길이와 발 접촉 시점은 GuardPlan/assets.json에 있다.

## 검증과 문제 확인

쿠킹된 Windows 패키지에서 Scripts/verify_guard_package.ps1을 실행했다. GuardPlan/Verification/results.json의 29개 검사는 실제 Enhanced Input 입력, 정면/후면/각도 경계/방어 불가/완전 방어, 방향 유지 이동, 한 번 입력과 유지 입력, 발 Sweep의 각 타 1회 및 피해 56 합계, 검 공격 복귀, 회피와 UI 해제를 확인한다. 화면 5장은 같은 패키지에서 촬영했다.

에디터 실행 파일에 -game만 붙인 상태에서는 Editor 전용 커스텀 의상 노드가 로드되지 않아 미쿠킹 AnimBP가 불완전하게 다시 컴파일될 수 있다. 이 실행에서 얻은 자세 화면은 완료 증거로 쓰지 않는다. PIE 또는 쿠킹된 게임을 사용한다. 최종 출력의 GroundMovement 존재 검사도 포함했다.

문제가 나면 먼저 IA_Guard 매핑, Guard 설정 참조, IsGuarding/IsKicking, AnimInstance의 가드 변수, ABP의 단일 DefaultSlot, 마지막 타격의 source/guarded/appliedDamage 순으로 확인한다. 같은 이름의 전신 슬롯을 보조 물리 앞뒤에 중복 추가하지 않는다.
'''
(root/'Docs/Combat/GUARD.md').write_text(readme,encoding='utf-8')
p=root/'Docs/IMPLEMENTATION_PROMPTS.md';s=p.read_text(encoding='utf-8');s+='''

## 2026-10-28 방향 고정 가드와 킥 2타

- 앞쪽 측면 버튼으로 Great Sword Blocking 진입, 유지 중 Blocking Idle을 재생한다.
- 시작 방향을 고정하고 상체 가드·하체 Walk/Strafe 이동을 합성한다. 가드 중 공격은 Kick/Side Kick 2타로 기존 공격처럼 추가 입력·유지로 연결한다.
- 정면 방어 판정을 포함하고 각도·피해 감소율은 전투 자료로 조절한다.
- 콤보 후 일반 대기로 복귀하고 재가드는 버튼을 놓고 다시 누르는 방식으로 한다. 제공된 PC 모델의 크기·두께를 바꾸지 않는다.
''';p.write_text(s,encoding='utf-8')
p=root/'Docs/Updates/README.md';s=p.read_text(encoding='utf-8');s+='''

## 추가 — 2026.10.28 방향 고정 가드와 킥 콤보

- 마우스 앞쪽 측면 버튼으로 가드 진입·유지를 추가했습니다. 뒤쪽 측면 버튼의 구르기는 유지합니다.
- 가드 시작 방향을 유지하며 전후좌우로 이동합니다. 상체 가드와 하체 이동을 합성하고 기존 수중 감속도 적용합니다.
- 가드 중 공격은 오른발 킥, 추가 입력·유지 시 왼발 사이드 킥으로 연결됩니다. 종료 후 누르고 있던 입력으로 재가드나 일반 검 콤보가 자동 시작되지 않습니다.
- 정면 방어와 피해 감소를 적용했습니다. 초기값은 좌우 60도·피해 70% 감소이며 전투 자료에서 조정할 수 있습니다. 킥 중·후면·방어 불가 공격은 방어하지 않습니다.
- 발 타격을 검날 판정과 구분하고 타별 중복 피해를 막았습니다. 새 모션의 발 접촉·큰 동작 알림을 기존 물튀김 경로에 연결했습니다.
- F1 마우스 도움말에 가드와 킥 안내를 추가했습니다. 후진 하체는 기존 주목 후진 모션을 재사용합니다.
''';p.write_text(s,encoding='utf-8')
p=root/'Docs/Combat/GuardPlan/PLAN.md';s=p.read_text(encoding='utf-8');s=s.replace('상태: 구현 전·모션 시안 검토','상태: 구현·쿠킹 패키지 검증 완료');s=s.replace('실제 게임 AnimBP·PC 리타게팅·무기·IK·피해 판정은 아직 구현하지 않았다.','이 자료는 원본 검토용으로 보존한다. 실제 구현은 [구현 설명](../GUARD.md), 쿠킹 패키지 화면·결과는 [검증 결과](Verification/results.json)를 참고한다.');s+='''

## 구현 결과

실제 구현에서는 기존 IK 리타게팅과 양손 그립을 재사용하고, 입력 활성 시각·킥 타격 및 예약 구간을 전투 자료로 둔다. 새 발 IK나 Sync Group을 추가했다는 뜻은 아니다. 발 접촉은 클립에서 추출한 Notify를 사용하며 반대 횡이동은 Mirror Data Table로 합성한다. 쿠킹 패키지의 입력·방어·이동·킥 검사 29개와 실제 PC 화면 5장을 확인했다. 검증용 임시 바닥과 표적은 VerifyGuard를 지정할 때만 생긴다.
''';p.write_text(s,encoding='utf-8')
p=root/'Docs/DEVELOPMENT_MEMO.md';s=p.read_text(encoding='utf-8');lines=s.splitlines();lines=[line for line in lines if not (line.startswith('- 2026-10-28: 앞쪽 측면 버튼 가드'))];s='\n'.join(lines)+'\n';s=s.replace('## 구현 완료','## 구현 완료\n\n- 2026-10-28: 앞쪽 측면 버튼 가드·방향 고정 이동·킥 2타·정면 피해 감소를 구현했다. 실제 PC 리타게팅과 패키지 검사 29개를 확인했다. [사용법과 기술 설명](Combat/GUARD.md) 참고.',1);p.write_text(s,encoding='utf-8')
p=root/'Docs/Explanations/content.json';data=json.loads(p.read_text(encoding='utf-8'))
a={
'id':'directional-guard','title':'방향 고정 가드·상하체 합성과 킥 콤보','summary':'앞쪽 측면 버튼으로 가드하고 시작 방향을 유지하며 이동한다. 공격 입력은 두 발의 킥으로 연결하고 정면 피해를 줄인다.','goal':'가드 모양만 재생하는 대신 입력·이동·무기·실제 피해·복귀를 하나의 상태 흐름으로 연결한다.','status':'구현됨','reviewed':'2026-10-28',
'steps':[
{'title':'입력 의도와 소유권','detail':'Enhanced Input이 ThumbMouseButton2를 IA_Guard로 전달한다. 시작·유지·해제는 기존 입력 수집기에 들어가고 CharacterGuardComponent는 저장 방향과 시간, 킥 단계와 입력 소비 여부를 관리한다. 일반 공격 요청을 가드가 소유할 때만 RequestKick으로 보낸다.'},
{'title':'물리 이동과 자세를 구분','detail':'CharacterMovement가 저장한 방향의 전후좌우로 실제 이동한다. AnimInstance는 그 속도를 같은 방향으로 투영한다. 원본 루트 수평 변위는 제거해 물리 이동과 중복되지 않게 하고 골반 높이 변화는 유지한다. 수중 감속은 기존 WadingMovement의 값을 한 번 적용한다.'},
{'title':'상체 가드와 하체 방향 이동','detail':'진입 0.5초는 원본 Blocking을 평가하고 유지 단계는 하체 BlendSpace에 Spine02 이상의 Blocking Idle 상체를 합성한다. 반대 횡이동은 하체 Mirror Data Table로 만들고 상체와 검 그립은 뒤집지 않는다. 후진은 기존 주목 후진 하체를 재사용한다.'},
{'title':'발의 전신 공격','detail':'킥에서는 가드 합성을 내리고 기존 DefaultSlot에서 전신 Montage를 재생한다. 첫 킥 도중 추가 입력 또는 공격 유지가 예약 구간에 들어오면 2타만 연결한다. 종료 후 입력이 풀릴 때까지 소비 상태를 보존해 검 콤보나 재가드가 자동 시작되지 않게 한다.'},
{'title':'판정과 화면 피드백 경로','detail':'활성 타격 구간에 오른발 또는 왼발의 이전·현재 위치를 구형 Sweep으로 연결하고 대상 집합으로 같은 타의 중복을 막는다. Kick 출처로 체력에 전달해 검 궤적·검 콤보 의뢰 이벤트와 구분한다. 새 발·동작 Notify는 기존 물튀김 경로를 사용한다.'},
{'title':'체력 차감 직전 정면 방어','detail':'피해 계산 뒤 공격 출처와 저장한 정면의 내적을 검사한다. 진입 활성 시간 이후 정면 피해만 줄인다. 감소량은 별도 방어 이벤트로 보내고 실제 피해가 0이면 일반 피해 이벤트는 생략하되 접촉 성공과 판정 결과는 남긴다. 킥·후면·지면 충격파·방어 불가 요청에는 감소하지 않는다.'},
{'title':'해제와 실제 패키지 검증','detail':'회피·점프·UI 패널·포커스 이탈·방어하지 못한 피격·사망에서 상태를 정리한다. 쿠킹된 게임에서 입력·방어·방향·킥·중복 방지·일반 공격 복귀 29개 검사와 PC 화면 5장을 확인했다. 미쿠킹 -game 실행의 누락된 의상 노드 화면은 최종 증거로 쓰지 않는다.'}],
'modules':[{'file':f,'role':r} for f,r in [('Source/MMO/GameplayInputBindings.cpp','액션 시작·유지·해제와 기존 입력 번호 유지'),('Source/MMO/TestLevelCharacter.cpp','가드 입력 순서, 이동 기준과 자동 회전의 우선순위'),('Source/MMO/CharacterGuardComponent.cpp','가드·킥 상태, 입력 소비, 발 Sweep과 정면 감소'),('Source/MMO/CharacterGuardSettings.h','방어 각도·감소율·속도·킥 자료'),('Source/MMO/CharacterLocomotionAnimInstance.cpp','가드 자세와 하체 속도 전달'),('Source/MMOEditor/GuardAnimationEditorLibrary.cpp','BlendSpace·상체 레이어·하체 미러 구성과 중복 슬롯 정리'),('Source/MMO/CombatHealthComponent.cpp','방어 후 실제 체력 감소와 이벤트 분리'),('Scripts/prepare_character_guard.py','원본 import·IK 리타게팅·클립과 자료 저장')]],
'stack':[{'name':n,'role':r} for n,r in [('Enhanced Input·C++ ActorComponent','기존 공격 입력 흐름을 유지하며 상태 소유권을 구분한다.'),('IK Rig·IK Retargeter·Animation Data Controller','다른 체격의 모션을 PC 골격에 연결하고 루트 수평 이동을 제거한다.'),('BlendSpace·Layered Blend per Bone·Mirror Data Table','가드 상체와 방향별 하체를 합성한다.'),('Animation Montage·Notify·WeaponPresentation','전신 킥, 기존 양손 검 표시와 수면 알림을 연결한다.'),('Sphere Sweep·내적·Data Asset','실제 발 접촉과 정면 방어 범위·피해를 데이터로 조정한다.'),('쿠킹 Windows 패키지 검사','에디터 노드 재컴파일의 영향을 제외하고 최종 게임 출력과 판정을 확인한다.')]],
'example':'정면에서 피해 10을 받으면 기본 감소율 0.7에 따라 3만 차감된다. 같은 공격이 후면에서 오면 10을 받는다. 완전 방어 1.0에서는 체력이 줄지 않아도 접촉은 성공 처리한다. 킥의 시험 피해는 24와 32이며 겹친 여러 프레임에 같은 표적이 있어도 각 타에 한 번씩, 합계 56만 적용된다.',
'cautions':['방어 120도·70% 감소와 피해 24/32는 초기 시험값이며 확정 밸런스가 아니다.','후진은 별도 대검 후진 원본이 없어 기존 하체를 재사용한다. 별도 적 AI·패리·스태미나·멀티플레이 복제를 새로 만들지 않았다.','새 발 IK나 Sync Group 추가를 완료한 것으로 설명하지 않는다. 기존 리타게팅과 실제 발 접촉 Notify를 사용한다.','같은 DefaultSlot을 보조 물리 앞뒤에 중복 만들지 않는다. 에디터 -game 단독 실행은 Editor 의상 노드를 읽지 못할 수 있으므로 PIE 또는 쿠킹된 게임을 사용한다.'],
'debug':['IA_Guard가 IMC_Gameplay의 ThumbMouseButton2에 매핑됐는지 확인한다.','PC 컴포넌트의 DA_CharacterGuard 참조와 원본 6개 클립 길이를 확인한다.','IsGuarding·IsKicking·저장 yaw·입력 소비 상태와 AnimInstance 가드 변수를 확인한다.','실제 출력에 GroundMovement가 있고 단일 DefaultSlot이 이동 상태를 평가하는지 확인한다.','피해 요청의 source·guardable·attackerPosition과 결과 guarded·preventedDamage·appliedDamage를 확인한다.'],
'checks':['Scripts/verify_guard_package.ps1','Docs/Combat/GuardPlan/Verification/results.json','Docs/Combat/GuardPlan/Verification/execution.json'],
'references':['Docs/Combat/GUARD.md','Docs/Combat/GuardPlan/PLAN.md','Docs/Combat/GuardPlan/assets.json','Source/MMO/GuardVerificationComponent.cpp'],
'history':[{'date':'2026-10-28','change':'방향 고정 가드와 상하체 합성·킥 2타·발 타격·정면 방어를 구현하고 쿠킹 패키지에서 29개 검사와 PC 화면을 확인했다.'}]}
data['articles']=[x for x in data['articles'] if x['id']!=a['id']]+[a];data['updated']='2026-10-28';p.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
