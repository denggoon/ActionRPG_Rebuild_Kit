# 방향 고정 가드와 킥 콤보

2026-10-28 구현, 2026-10-29 카메라 기준 이동·킥 속도 개선. 제공된 6개 Great Sword FBX를 PC 골격에 리타게팅했다. 원본 FBX·PC 메시·UV·골격 비율은 바꾸지 않았다.

## 조작

- 마우스 측면 앞 버튼을 누르면 Blocking으로 진입하고 누르는 동안 Blocking Idle을 유지한다. 뒤쪽 측면 버튼의 구르기는 그대로다.
- W/S/A/D와 조이스틱은 카메라의 수평 방향을 기준으로 이동한다. 가드 시작 방향은 그대로 고정한다. 화면 아래를 보며 가드한 상태에서 W를 누르면 화면 위로 이동하며 캐릭터는 후진 하체 모션을 사용한다.
- 가드 중 공격하면 오른발 Kick이 나온다. 추가 입력이나 공격 유지로 왼발 Side Kick까지 연결한다. 한 번 짧게 누르면 1타로 끝난다.
- 종료 후 일반 이동/대기로 돌아온다. 가드를 다시 쓰려면 앞쪽 측면 버튼을 놓았다가 누른다. 같은 공격 유지가 검 콤보로 이어지지 않는다.
- 회피·점프·UI 조작·포커스 이탈·방어하지 못한 피격·사망은 가드를 정리한다. 킥 중에는 방어하지 않는다.
- F1 마우스 안내에도 앞쪽 측면 가드와 가드 중 킥을 표시한다.

## 처리 흐름과 기술

1. Enhanced Input의 IA_Guard를 IMC_Gameplay의 ThumbMouseButton2에 연결한다. 기존 입력 배열의 끝에 추가해 다른 액션 번호를 유지한다.
2. CharacterGuardComponent가 진입 시간, 저장한 수평 방향, 킥 단계, 입력 소비 상태를 소유한다. CharacterCombatComponent의 공격 요청을 가드가 소유할 때만 킥으로 보낸다.
3. CharacterMovement는 실제 PlayerViewPoint의 수평 카메라 방향에 이동 입력을 투영한다. AnimInstance가 실제 속도를 가드 방향에 다시 투영해 전진·후진·횡이동 하체를 선택한다. 대각선은 정규화하고 기존 WadingMovement의 감속을 한 번 곱한다.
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

쿠킹된 Windows 패키지에서 Scripts/verify_guard_package.ps1을 실행했다. GuardPlan/Verification/results.json의 30개 검사는 실제 Enhanced Input 입력, 정면/후면/각도 경계/방어 불가/완전 방어, 방향 유지 이동, 한 번 입력과 유지 입력, 발 Sweep의 각 타 1회 및 피해 56 합계, 검 공격 복귀, 회피와 UI 해제를 확인한다. 화면 5장은 같은 패키지에서 촬영했다.

에디터 실행 파일에 -game만 붙인 상태에서는 Editor 전용 커스텀 의상 노드가 로드되지 않아 미쿠킹 AnimBP가 불완전하게 다시 컴파일될 수 있다. 이 실행에서 얻은 자세 화면은 완료 증거로 쓰지 않는다. PIE 또는 쿠킹된 게임을 사용한다. 최종 출력의 GroundMovement 존재 검사도 포함했다.

문제가 나면 먼저 IA_Guard 매핑, Guard 설정 참조, IsGuarding/IsKicking, AnimInstance의 가드 변수, ABP의 단일 DefaultSlot, 마지막 타격의 source/guarded/appliedDamage 순으로 확인한다. 같은 이름의 전신 슬롯을 보조 물리 앞뒤에 중복 추가하지 않는다.


## 2026-10-29 카메라 기준 이동과 빠른 킥

입력의 기준과 방어의 기준을 구분했다. PlayerController.GetPlayerViewPoint의 yaw로 W/S/A/D·조이스틱 이동 벡터를 만들고, 회전 금지는 기존 GuardFacing으로 유지한다. 하체는 이 실제 월드 속도를 캐릭터 정면·오른쪽에 내적하므로, 화면 위로 움직이는 것이 현재 가드 방향에서는 뒤로 걷기일 수도 있다. 주목 중에도 가드 중의 입력은 카메라 기준이다. 가드 밖의 기존 주목 이동은 바꾸지 않았다.

킥은 기본 검 공격과 같은 구간별 속도 보간 원리를 사용한다. 준비 2.4배, 판정 2.8배, 회복 2.6배이며, 연결된 2타의 준비만 3.8배로 빠르게 재생한다. 원본 길이와 준비 자세 자체를 잘라내지 않는다. 2타 예약이 있으면 1타의 hitEnd 이후이면서 진행도 0.64에 도달할 때 연결한다. 늦은 추가 입력도 예약 구간 안이라면 받을 수 있다. 판정 크기·피해는 바꾸지 않았다.

빠른 재생에서는 한 프레임이 판정의 끝을 지날 수 있다. 이전·현재 진행도와 hitStart/hitEnd가 겹치는 구간만 선형 보간해 발 Sweep의 시작과 끝을 제한한다. 타별 중복 방지는 기존 대상 집합을 쓴다. Montage Notify는 같은 애니메이션 시간에 남아 있어 빨라진 재생을 따라 실행된다.

추가 전투 자료는 FGuardKickStage의 windupPlayRate/swingPlayRate/recoveryPlayRate/chainedWindupPlayRate/chainAt다. Scripts/tune_guard_camera_combat.py로 실제 에셋에 저장하며 [적용 자료](GuardPlan/camera-kick-timing.json)에 값이 있다.

30fps로 제한한 쿠킹 패키지에서 [검사 74개](GuardCameraKick/Verification/results.json)를 통과했다. 가드 4방향 × 카메라 2방향 × W/S/A/D·대각선 조이스틱 5가지의 40조합, 기존 방어·피해·중복 방지, 한 번 입력·유지·판정 중 추가 클릭을 검사했다. 관측값은 1타 0.610초, 유지 입력 2타 전체 1.010초, 추가 클릭으로 2타가 시작된 시점은 1타 시작 후 0.433초다. 프레임과 환경에 따른 차이가 있으며 확정 밸런스 수치는 아니다.


## 2026-10-29 양손 그립 보정

PC에는 손가락 뼈가 없어 원본의 쥐는 손 회전이 전달되지 않았다. 평상시 기본 손 정점·웨이트를 유지한 별도 GuardHandGrip 모프를 만들고 가드·킥에만 켠다. 오른손 손바닥 기준으로 검을 고정하고 왼팔은 길이를 늘리지 않는 Two Bone IK로 맞춘다. 상세 원인·모듈·제작 과정은 [대검 양손 그립](WeaponGrip/README.md), 최종 30fps 패키지 검사 90개는 [검증 결과](WeaponGrip/Verification/results.json)를 참고한다.
