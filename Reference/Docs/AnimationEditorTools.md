# 애니메이션 에디터 제작 도구

기존 `SeoyoonAnimationEditorLibrary`를 기능별 도구로 분리했다. 두 도구는 `MMOEditor` 모듈에만 포함되며, 결과는 저장된 애니메이션·Blend Space·ABP 에셋이다. 게임 실행 중 자세 보정이나 에셋 생성 함수를 호출하지 않는다.

## 파일별 역할

- `Source/MMOEditor/LocomotionAnimationEditorLibrary.h/.cpp`: 제자리 클립 구간 추출, 재생 속도와 루트 높이 정책 적용, 이동·점프 ABP 구성.
- `Source/MMOEditor/AnimationPostureBaker.h/.cpp`: 클립의 목·머리 회전을 설정에 따라 보정. 위치·크기와 다른 본의 트랙은 유지한다.
- `Scripts/AnimationProfiles/Seoyoon.json`: Seoyoon의 본 이름, 목·시선 보정 값, 에셋 이름, AnimInstance 부모 클래스, 이동 속도.
- `Scripts/apply_character_locomotion.py`: 위 설정과 두 도구를 호출하여 Seoyoon 에셋을 생성하고 캐릭터에 연결한다.

## 로코모션 구성

`BuildLocomotionBlueprint`에 `FLocomotionBlueprintSettings`를 전달한다. 클립 순서는 Idle, Walk, Run, JumpStart, Fall, Landing이다. 부모 AnimInstance에는 float 변수 `_speed`, `_movementPlayRate`와 bool 변수 `_jumpTriggered`, `_inAir`, `_grounded`가 있어야 한다. 기존 에셋을 재사용할 때 부모 클래스와 골격이 다르면 실패하므로, 다른 구성에는 새 에셋 이름을 지정한다.

`BakeInPlaceClip`은 자세를 보정하지 않는다. `airbornePose`는 루트 높이를 기준 높이에 고정하며, `clampRootHeight`는 상승하는 루트 높이를 제한한다. 이전의 `JumpStart` 파일 이름 검사는 명시적인 인자로 바꿨다.

## 자세 보정 순서

원본 리타깃 모션에서 제자리 클립을 먼저 생성하고, 그 클립에 `BakePosture`를 한 번 호출한 뒤 저장한다. 값을 바꿀 때도 원본에서 클립을 다시 생성한다. 이미 보정된 클립에 보정을 반복 적용하면 시선 움직임이 추가로 축소될 수 있다.

`FAnimationPostureSettings`는 목·머리·얼굴 표식 본 이름과 보정 값을 받는다. 현재 알고리즘은 머리가 목의 직접 자식이고, 얼굴 표식으로 정면 방향을 계산할 수 있는 골격을 지원한다. 필요한 본이나 트랙이 없으면 클립을 변경하지 않고 실패한다.

Seoyoon의 값은 이전과 같은 목 정면 비율 0.0875, 시선 움직임 비율 0.2, 시선 기준 +2도, 범위 -5~8도다. C++ 도구에는 Seoyoon의 클래스나 본 이름을 고정하지 않았다.

## 검증과 복구

에디터 타깃 빌드 후 새 도구로 여섯 클립과 ABP를 재생성하고 저장 후 검증했다. 변경 전후 각 클립의 다섯 시점에서 모든 본의 위치·회전·크기를 비교했으며, 위치·크기 차이는 0이고 회전 차이는 최대 약 0.00004도였다. 클립 길이와 재생 속도도 동일하다. 자세 범위와 반복 경계, 골격 및 ABP 연결 검증도 통과했다.

비교 결과는 `Docs/Porting/SeoyoonLocomotion/editor-refactor-verification.json`에, 기존 소스·호출 스크립트·에셋은 `Saved/Backups/AnimationEditorRefactor_20261006`에 보관했다. 기존 `SeoyoonAnimationEditorLibrary.h/.cpp`는 제거하고 호출부를 새 클래스 이름으로 갱신했다. 런타임 클래스는 이후 `CharacterLocomotionAnimInstance`로 변경했으며 캐릭터 에셋 이름은 유지했다.

## 머리 좌우 기울기 보정

`FAnimationPostureSettings._headRollMotionScale`로 얼굴 정면 축 주위의 좌우 기울기 보존 비율을 지정한다. 기본값 1은 기존 동작을 유지하며, Seoyoon 프로필에는 0을 지정하여 얼굴의 위쪽 축을 수직 방향에 맞춘다. 시선의 높이와 정면 방향, 목의 자세는 유지한다. 걷기뿐 아니라 혼합되는 Idle·Run과 점프 클립에도 같은 기준을 적용한다.

수정 전 좌우 기울기는 Walk 최대 약 4.3도, Run 약 14.1도였다. 저장 후 각 클립 61개 시점에서 검사한 최대 잔여 기울기는 약 0.02도다. `check_animation_head_roll.py`는 저장된 클립, `verify_animation_head_roll_play.py`는 실제 PIE 메시 본의 좌우 기울기와 ABP 전환을 검사한다. 보정은 원본 리타깃 모션에서 클립을 재생성한 뒤 적용한다.

## 관성 블렌딩 노드 복구

`EnsureInertializationNode`는 기존 ABP의 최종 포즈 입력을 유지하면서 `Inertialization` 노드를 출력 앞에 연결하고 컴파일한다. 이미 출력에 연결되어 있으면 다시 만들지 않는다. `BuildLocomotionBlueprint`도 생성 마지막에 이 함수를 호출하여 재생성 시 누락을 막는다.

UE 5.8의 새 전환 노드는 활성 상태로 재진입할 때 관성 블렌딩을 요청할 수 있다. 이를 처리할 노드가 없어서 `Fall → JumpStart` 전환에서 오류가 발생했다. `fix_locomotion_inertialization.py`는 현재 ABP의 상태·전환 조건을 다시 만들지 않고 노드만 복구한다. 기존 소스와 ABP는 `Saved/Backups/InertializationFix_20261006`에 보관했다.

관성 블렌딩 노드 추가로 컴파일된 노드 번호가 바뀌므로, 런타임 `GetLocomotionState`도 고정 번호 0 대신 상태 머신 이름으로 조회하도록 수정했다. 상태 머신이 없으면 `NAME_None`를 반환한다. 이는 검증 함수에서 잘못된 노드 메모리를 읽어 발생하던 크래시를 방지한다.

## 공통 캐릭터 기능 네이밍

공통 런타임 클래스 `SeoyoonAnimInstance`를 `CharacterLocomotionAnimInstance`로 변경했다. 클래스 이름 변경은 `Config/DefaultEngine.ini`의 Core Redirect로 호환 처리하고, 기존 ABP와 캐릭터 BP를 새 클래스 연결 상태로 다시 저장했다. 이동·점프 상태 전달과 상태 조회 방식은 동일하다.

제작·검증·LOD 스크립트 14개도 기능 이름으로 변경했다. 호출부와 문서의 스크립트 경로를 함께 갱신했으며, 전체 대응표는 `Docs/Porting/SeoyoonLocomotion/character-naming-map.json`이다. 캐릭터 자체를 식별하는 에셋과 전용 설정 `Scripts/AnimationProfiles/Seoyoon.json`에는 이름을 유지했다. 현재 제작 스크립트의 대상은 기존 Seoyoon 설정이며, 이름 변경이 모든 스크립트를 임의 골격에 자동 적용 가능하게 만드는 것은 아니다.

앞으로 공통 기능 파일과 클래스에는 캐릭터 이름을 붙이지 않는 기준을 `AGENTS.md`에 기록했다. 이전 소스·설정·대상 스크립트와 ABP는 `Saved/Backups/CharacterNaming_20261006`에 보관했다.
