# Seoyoon 로코모션 교체

작업일: 2026-10-06. 대상: Unreal MMO 프로젝트의 `BP_Seoyoon`.

## 선택과 원본

사용자가 제공한 `Female Basic Locomotion Pack`을 사용한다. 두 팩의 FBX 객체 ID와 저장 정보는 다르지만, 이름별로 연결된 애니메이션 곡선의 키 시각과 값을 비교한 결과 Idle, Walking, Running, Jump, Left Turn, Right Turn은 동일했다. Basic에는 좌우 회전 변형 두 파일이 추가되어 있다. 상세 근거는 `fbx-comparison.json`에 기록했다.

새 에셋은 `/Game/Characters/Seoyoon/Locomotion`에 저장했다. Seoyoon 메시, 골격, 재질을 유지하며 Mixamo 기준 메시에서 기존 Seoyoon 골격으로 리타깃한 모션을 사용한다. 척추 체인은 Mixamo의 Spine–Spine2, Seoyoon의 Spine02–Spine으로 대응하고 팔·다리·발끝·머리 체인을 명시했다. 대상 기준 자세를 자동 정렬한 뒤 FK와 골반 동작을 베이크했다. 원본 및 리타깃 결과는 별도 하위 폴더에 보존한다.

## 실제 재생 구조

`ABP_SeoyoonLocomotion`의 AnimGraph 안에 `이동과 점프` 상태 머신을 구성했다. `USeoyoonAnimInstance`는 이동 속도, 공중 여부, 실제 착지 여부와 점프 횟수 변화만 전달한다. 캐릭터 Tick의 `PlayAnimation` 호출을 제거했다.

- GroundMovement: `BS_SeoyoonMovement`에서 Idle 0cm/s, Walk 180cm/s, Run 450cm/s를 블렌딩한다.
- JumpStart: Mixamo Jump의 0.2–0.7초 구간을 약 0.317초에 재생한다.
- Fall: Jump의 0.933초 하강 자세를 유지한다. 별도의 동적인 낙하 루프 클립은 아니다.
- Landing: 실제 접지가 발생하면 Jump의 1.067–1.667초 구간을 약 0.433초에 재생한다.
- 첫 점프와 2단 점프에 JumpStart로 진입한다. Fall에서 2단 점프를 하면 JumpStart로 다시 전환한다.
- 착지 직후 다시 뛰거나 발판에서 떨어지는 경우 Landing 중에도 해당 공중 상태로 전환한다.

전체 클립의 평면 루트 이동을 제거했다. JumpStart의 루트 상승과 Fall의 높이 변화도 제거하여 CharacterMovement의 점프 궤적과 중복되지 않게 했다. Landing의 무릎 굽힘은 보존했다. 원본 리타깃 궤적에서 걷기는 약 163.83cm/s, 달리기는 약 368.45cm/s로 측정되어 재생 속도를 각각 약 1.10배와 1.22배로 조정했다. 기존 1초 이후 이동 가속에는 ABP의 추가 재생 배율이 적용된다.

## 검증

- MMOEditor Win64 Development 빌드 성공.
- MMO Win64 Development 게임 타깃 빌드 성공. 패키지 전체 쿠킹 검증은 이 작업에 포함하지 않았다.
- 저장 후 재로딩한 BP의 AnimClass가 `ABP_SeoyoonLocomotion_C`임을 확인했다.
- 여섯 클립의 골격 일치, 루트 모션 비활성화, 평면 루트 이동 제거를 확인했다.
- 반복 경계 회전 차이: Idle 최대 약 0.04도, Walk·Run·Fall 약 0도.
- PIE에서 아날로그 Walk·Run, JumpStart–Fall–Landing, Fall에서 2단 점프 재진입, 착지 후 지상 복귀를 매 프레임 기록해 통과했다.
- `asset-verification.json`, `play-verification.json`에 수치와 실제 상태 기록을 저장했다. PNG 캡처는 해당 폴더에 있다. 자동 입력 검증이며 물리 키보드·마우스를 사람이 조작한 검증은 아니다.

## 복구 기준

교체 이전 소스, 프로젝트 모듈 설정과 `BP_Seoyoon.uasset`은 `Saved/Backups/SeoyoonLocomotion_20261005`에 복사했다. 원본 애니메이션 에셋은 삭제하지 않았다. 소스 복구 시에는 에디터를 종료하고 백업을 복원한 뒤 에디터 타깃을 다시 빌드해야 한다.

## 재현 스크립트

`compare_mixamo_fbx.py`는 원본 모션 비교, `prepare_mixamo_locomotion.py`는 원본 임포트, `retarget_mixamo_locomotion.py`는 IK 리타깃, `apply_character_locomotion.py`는 제자리 클립과 ABP 생성·연결, `check_locomotion_assets.py`와 `verify_character_locomotion.py`는 에셋 및 PIE 검증을 수행한다. PIE 검증 스크립트는 에디터에서 실행한 뒤 PIE를 시작하는 순서다.

## 2026-10-06 머리 방향 보정

최초 리타깃에서는 Head가 체인의 끝 관절이라 자동 정렬이 얼굴 방향까지 맞추지 못했다. 그 결과 원본 Idle의 얼굴 기울기 약 -4도가 Seoyoon에서 약 -35도로 변했다. 팩 자체의 자세 문제가 아니라 리타깃 기준 자세 보정 누락이었다.

대상 골격의 `headfront` 표식으로 얼굴의 기준 방향을 계산하고, 자동 정렬 후 Head의 회전 오프셋을 보정했다. 임의의 고정 각도를 모션마다 더하지 않고 원본의 머리 움직임을 보존한다. Idle·Walking·Running·Jump의 여러 시점에서 원본과 대상의 얼굴 기울기 차이는 최대 약 0.0003도였다. 보정 결과를 실제 여섯 ABP 클립에 다시 베이크하고 저장 후 재로딩하여 확인했다.

재생성 과정에서 저장 직전 기존 에셋을 로딩하면 새로 만든 데이터가 이전 디스크 데이터로 덮이는 문제도 수정했다. 기존 에셋을 먼저 로딩한 뒤 트랙을 갱신하며, 리타깃 소스 메시와 기준 자세 정보도 함께 보존한다.

`head-before.json`과 `head-after.json`에 비교값을 저장했다. 수정 전 에셋은 `Saved/Backups/SeoyoonHead_20261006`에 보관했다. 리타깃 결과를 다시 베이크할 때는 `apply_character_locomotion.py` 커맨드렛에 `-RebakeSeoyoon`을 전달한다. 기존 동작 클립은 이 인자 없이 다시 생성되지 않는다.


## 2026-10-06 목 자세와 이동·점프 시선 보정

원본과 얼굴 방향이 일치해도 Seoyoon의 긴 목과 캐릭터 비율에서는 목이 앞으로 빠진 자세와 아래로 향한 시선이 두드러졌다. 재생용 여섯 모션에 별도의 자세 보정을 베이크했다. 목에서 머리로 향하는 축은 수직에서 약 5도만 앞으로 기울도록 정렬하고, 머리의 월드 방향은 독립적으로 보정하여 상체가 숙여져도 정면 시선을 유지한다. 고개의 기존 위아래 움직임은 20%를 남기며, 약 2도 위로 기준을 올리고 -5~8도 범위로 제한한다. 손·발·몸통 트랙과 루트 이동 정책은 유지한다.

저장 후 61개 시점을 검사한 결과 Idle 시선은 약 +1.18~+1.82도, Walk는 +1.74~+2.60도, Run은 -3.13~+0.35도, JumpStart는 -3.41~-0.26도, Fall은 -1.43도, Landing은 -0.15~+1.33도였다. 목의 기울기는 전 구간 약 5도다. `posture-verification.json`에 수치를 기록했다. `check_animation_posture.py`는 실제 재생용 클립을 검사하며, 기존 `check_retarget_head_alignment.py`는 자세 보정 전 리타깃 결과와 원본의 방향 일치만 검사한다.

`verify_animation_posture_play.py`로 가까운 옆모습을 촬영하고 ABP 이동·점프·2단 점프·착지를 검사한다. 결과는 `PostureSide`에 기록한다. 이번 보정 전 에셋과 C++ 소스는 `Saved/Backups/SeoyoonPosture_20261006`에 보관했다.

## 에디터 도구 구조 변경

제작 도구를 `LocomotionAnimationEditorLibrary`와 `AnimationPostureBaker`로 분리하고, 캐릭터별 값은 `Scripts/AnimationProfiles/Seoyoon.json`으로 옮겼다. `apply_character_locomotion.py`는 원본에서 제자리 클립 생성 → 설정에 따른 자세 보정 → ABP 구성 순서로 새 도구를 호출한다. 기존 클립과 ABP 이름 및 런타임 연결은 유지한다. 자세한 역할·호출 조건·검증 결과는 `Docs/AnimationEditorTools.md`를 참고한다.

## 2026-10-06 머리 좌우 기울기 보정

시선 높이 보정 이후에도 원본의 머리 좌우 기울기가 남아 있었다. Seoyoon 프로필의 `head_roll_motion_scale`을 0으로 지정하고, 얼굴 정면 축을 중심으로 위쪽 축을 바로 세우도록 `AnimationPostureBaker`를 확장했다. 범용 기본값은 1로 기존 좌우 움직임을 보존한다. Walk는 최대 약 4.3도, Run은 약 14.1도 기울어졌으며, 저장 후 잔여 기울기는 전 클립 최대 약 0.02도다.

`head-roll-before.json`과 `head-roll-verification.json`에 비교 수치를 기록했다. `HeadRollVideo`는 사용자 영상에서 추출한 확인용 프레임이며, `HeadRollPlay`는 수정 후 PIE 캡처와 실제 메시 본의 기울기·상태 전환 기록이다. 수정 전 소스·설정·클립은 `Saved/Backups/SeoyoonHeadRoll_20261006`에 보관했다.

실제 PIE에서도 모든 이동·점프·착지 상태를 통과했고, 전환 중 남은 머리 좌우 기울기는 최대 약 0.50도였다. 초기 배치 회전은 `Rotator`의 축 이름을 명시하여 테스트용 배치가 캐릭터를 기울이지 않도록 수정했다. 최종 기록은 `HeadRollPlay/play-verification.json`이다.

## 2026-10-06 관성 블렌딩 오류 수정

최종 포즈 경로를 상태 머신 → Inertialization → Output Pose로 연결했다. 기존 ABP의 상태와 전환 조건은 유지했고, 생성 도구도 같은 노드를 포함하도록 수정했다. 상태 조회 함수는 노드 번호 0 고정 접근을 제거하고 상태 머신 이름으로 안전하게 조회한다.

에디터·Windows 게임 타깃 빌드와 실제 PIE 이동·2단 점프·착지·머리 보정 검증이 통과했다. `Fall → JumpStart` 전환을 확인했으며, 최종 실행 로그에 관성 블렌딩 오류와 크래시는 없었다. `inertialization-fix.json`과 `inertialization-play-verification.json`에 결과를 기록했다. 수정 전 파일은 `Saved/Backups/InertializationFix_20261006`에 보관했다.

## 공통 캐릭터 코드 이름 변경

공통 AnimInstance는 `CharacterLocomotionAnimInstance`를 사용한다. 기존 `SeoyoonAnimInstance` 클래스 참조는 Core Redirect로 연결하고 ABP를 다시 저장했다. 제작·검증 파일은 캐릭터 이름을 제외한 기능 이름으로 변경했고, 호출부와 문서도 갱신했다. 대응표는 `character-naming-map.json`, 에셋 연결 검증은 `character-naming-verification.json`이다. 현재 전체 클립 검증은 `Scripts/check_character_locomotion.py`, 실제 플레이 검증은 `Scripts/verify_animation_head_roll_play.py`로 실행한다.

이름 변경 후 에디터·Windows 게임 타깃 빌드, 저장된 클립·머리 보정 검사와 실제 PIE 이동·2단 점프·착지 검증이 통과했다. 기존 관성 블렌딩 노드와 머리 보정도 유지됨을 확인했다. 현재 클래스 연결·빌드·플레이 결과는 `character-naming-verification.json`에 기록했다.
