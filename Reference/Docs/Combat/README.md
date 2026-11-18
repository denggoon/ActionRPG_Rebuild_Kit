# 대검 공격

좌클릭 또는 HUD 공격 버튼으로 1타를 시작한다. 공격 중 다시 입력하면 다음 타를 한 번 예약한다. 3타에서 다음 입력이 예약되면 1타로 다시 이어져 `1→2→3→1` 순서로 반복한다. 순환 중에는 무기를 유지하고, 다음 타가 예약되지 않은 마지막 공격 종료 또는 이동 취소 시에만 회수 효과를 재생한다. 1·2타는 `Two Hand Sword Combo.fbx`의 앞 두 타격, 3타는 `Great Sword Jump Attack.fbx`를 사용한다. 기본 상태에서는 무기가 숨겨진다.

## 전진과 연결

지상 콤보는 준비·휘두르기·회복을 서로 다른 속도로 재생한다. 준비는 1.3~1.45배, 휘두르기는 2.05~2.15배, 회복은 1.65~1.85배다. 속도 경계는 부드럽게 보간하고 2타→3타의 관성 블렌딩은 0.15초로 조정했다. 실제 PIE에서 1타 약 0.46초, 2타 약 0.46초, 3타 약 0.96초로 측정되어 전체 3.37초에서 약 1.88초로 줄었다. 공중 내려찍기의 속도는 유지한다.

전진 누적 시간은 몽타주의 가변 재생 속도와 함께 진행한다. 빨라진 모션에서도 각 타격의 전진 거리 90·110·180cm를 유지한다. 속도 설정은 각 공격 단계의 `_windupPlayRate`, `_swingPlayRate`, `_recoveryPlayRate`와 `Scripts/AnimationProfiles/GreatswordTiming.json`에 있다. `Scripts/tune_ground_attack_timing.py`로 적용하며 공격 에셋을 다시 생성할 때도 이 설정을 적용한다. 측정 결과와 회귀 검증은 `ground-timing-verification.json`, `ground-timing-suite-verification.json`에 기록한다.

- 각 타격이 바라보는 방향으로 90cm, 110cm, 180cm 전진한다. 기존 35cm, 45cm, 80cm에서 전체 전진을 약 2.4배 늘렸다. 이동 입력은 방향 전환에만 쓰고, 동작 후반에 다음 타가 예약되지 않은 경우 이동으로 취소한다.
- 1타는 진행도 12~70%, 2타는 22~76%, 3타는 6~43%에 전진한다. 발을 내딛고 검을 휘두르는 구간, 점프 후 내려찍는 구간에 추진력을 분산하고 회복 자세에서는 멈춘다. 이동 가속·감속 곡선은 기존 sin² 형태를 유지한다.
- 전진은 타격 구간에만 부드럽게 가속·감속한다. `CharacterMovement`의 루트 모션 소스를 사용하므로 벽 충돌과 지면 처리를 유지한다. 프레임마다 누적 거리의 차이를 계산하여 긴 프레임에도 거리가 늘어나지 않는다.
- 2타는 원본 0.8~1.633333초, 3타는 원본 0.433333~2.166667초를 사용한다. 3타의 별도 준비 동작을 줄이고 0.15초 관성 블렌딩으로 2타의 포즈와 속도를 이어받는다. 기존 ABP의 Slot 뒤 Inertialization 노드가 이 요청을 처리한다.

## 공중 내려찍기

일반 점프와 더블 점프 도중 같은 공격 입력을 누르면 `Great Sword Casting.fbx`의 공중 내려찍기를 실행한다. 원본 30fps 기준 10~22프레임의 검 올리기와 42~74프레임의 내려치기를 사용하므로 23~41프레임의 대기 동작이 제외된다. 두 동작은 각각 약 0.18초와 0.35초로 재생한다.

검을 올릴 때 약 20cm의 짧은 추가 상승을 주고 중력으로 즉시 감속·낙하한다. 내려치는 동작 후반에는 낙하를 가속하고, 검을 내린 자세가 완성되면 수직 급강하한다. 공중에서 위치를 고정하는 구간은 없다. 가로 이동 입력과 추가 점프는 차단하며 방향 선회는 허용한다. 지면 충돌은 CharacterMovement가 판단하고, 착지 후 같은 자세를 0.35초간 유지한다. 유지가 끝나면 무기가 사라지고 Idle 또는 입력 중인 이동으로 복귀한다. 공격에 사용한 중력 설정은 착지·취소 시 복원한다.

좌클릭을 누른 채 유지하면 지상 콤보가 자동으로 반복된다. 유지 입력은 다음 타를 즉시 예약하는 클릭 입력과 구분하므로 버튼을 놓으면 현재 타격이 끝나고 회수된다. HUD 위의 클릭은 월드 공격 유지 입력으로 사용하지 않는다. 공중 공격 후에도 계속 누르고 있으면 회복 이후 지상 콤보로 이어진다. `held-attack-verification.json`은 한 번의 누름·해제만으로 두 번의 콤보가 반복되고 추가 타 없이 종료되는지 기록한다.

공중 공격의 목은 원본에서 최대 10도, 머리는 최대 15도까지만 보정한다. 로코모션에서 사용한 수직 목·수평 시선 강제를 깊게 숙이는 공격에 그대로 적용하면 목이 원본보다 약 120도 회전하는 문제가 있었다. 원본에서 다시 베이크하고 공격용 보정 제한을 적용해 목이 상체를 따라 숙여지도록 수정했다. 기존 Idle·걷기·달리기 보정은 유지한다. 회전량의 전후 검증은 `air-neck-verification.json`, 순환 중 무기 유지와 마지막 회수 검증은 `combo-cycle-verification.json`에 기록한다.

`DA_SeoyoonAttacks`의 `_airRecoveryDuration`과 `_airDiveSpeed`에서 착지 유지 시간과 낙하 속도를 조절할 수 있다. 생성 스크립트는 `Scripts/prepare_air_attack.py`, `Scripts/apply_air_attack.py`이며 기존 지상 공격 에셋을 재생성하지 않는다. 실제 점프·더블 점프, 수평 이동 잠금, 방향 수정, 착지 유지와 지상 공격 회귀 결과는 `air-slam-suite-verification.json`에 기록한다.

## 검 궤적과 공중 착지 연출

지상 1·2·3타에는 흰빛 테두리와 금빛 잔광의 검 궤적만 재생한다. 공중 내려찍기에는 검을 내리는 구간의 궤적과 실제 착지 순간의 짧은 섬광, 퍼지는 충격파, 흙먼지와 불꽃을 겹친다. 지상 콤보와 일반 점프 착지에는 지면 충격 효과가 없다.

궤적은 양손 정렬이 끝난 실제 검의 위치를 따라 생성하고 0.10초 동안 사라진다. 충격파는 0.38초, 섬광은 0.12초, 먼지는 최대 0.65초에 끝난다. 지면을 추적해 높이와 경사에 맞추며, 공중 공격의 착지를 한 번만 처리해 충격 효과가 중복되지 않는다. 충돌이나 피해 판정은 추가하지 않는다.

착지 효과는 지면 가까이에서 발생하고 높은 풀에 자연스럽게 가려진다. 풀 위로 보이도록 추가했던 수직 섬광과 먼지·불꽃의 높이 증가는 제거했다.

충격파 중심은 캐릭터의 실제 착지 바닥을 기준으로 바라보는 방향의 65cm 앞에 놓는다. 별도의 Visibility 충돌면 대신 CharacterMovement의 착지 접촉면에 투영해 효과가 공중의 배경 충돌면으로 올라가지 않게 한다. `_groundImpactForwardOffset`으로 검 접촉 위치까지의 전방 거리를 조절한다.

공통 코드 `CombatEffectsComponent.*`와 `/Game/Combat/Effects/Materials`의 세 머티리얼을 사용한다. 캐릭터별 설정은 공격 데이터의 `_attackGlowMaterial`, `_attackDustMaterial`, `_attackImpactMaterial`, 각 타격의 `_trailStart`, `_trailEnd`다. 리소스 구성은 `Scripts/apply_combat_effects.py`로 재실행할 수 있다. 메시 컴포넌트는 한 개를 재사용하고 궤적 표본 24개, 동시 충격 4개를 상한으로 둔다. 효과가 없는 동안 메시를 갱신하지 않는다.

`effects-verification.json`은 좌클릭 유지에 의한 두 번의 콤보, 지상 충격 미발생, 일반 점프 충격 미발생, 점프·더블 점프의 착지 충격 각 1회, 잔여 효과 정리를 기록한다. 전체 공격·이동 회귀 검증은 `effects-suite-verification.json`, 실제 필드의 원본·젤다·마비노기 모바일·트오세 모드 확인은 `effects-mainset-verification.json`에 기록한다.

## 수정 위치

- 공통 런타임: `Source/MMO/CharacterCombatComponent.*`, `CharacterAttackSet.h`, `WeaponPresentationComponent.*`.
- 에디터 제작 도구: `Source/MMOEditor/CharacterCombatEditorLibrary.*`. 게임 빌드에는 포함되지 않는다.
- 캐릭터별 설정: `/Game/Characters/Seoyoon/Combat/DA_SeoyoonAttacks`. 각 단계의 `_advanceDistance`, `_advanceStart`, `_advanceEnd`, `_movementCancelStart`를 조절할 수 있다.
- 에셋 재생성: `Scripts/apply_character_attacks.py`. 구간·블렌딩·전진의 기준값은 `definitions`에 있다. 재생성 시 수동으로 바꾼 기준값을 이 스크립트에도 반영한다.
- 공격 에셋은 해당 캐릭터 이름을 사용하고, 공통 시스템은 역할 이름을 사용한다.

## 검증

`advance-verification.json`은 실제 PIE의 3타별 전진 거리, 좌클릭, 방향 입력, 임시 벽 충돌, 무기 회수를 기록한다. 임시 벽은 에디터 전용 검증 함수로 PIE에만 생성하고 제거하며 레벨에 저장하지 않는다. `transition-verification.json`은 2타→3타 전환 프레임의 손·머리 위치 변화, `regression-verification.json`은 공격 취소와 기존 이동·점프 검증을 기록한다.
