# TestLevel 포팅 조사 및 구현 기준

조사일: 2026-09-29. 원본: `D:/Portfolio/UnityProjects/MMO_Unity6000_4_8_f1`, Unity 6000.4.8f1.
대상: `D:/Portfolio/UnrealProjects/MMO`, Unreal Engine 5.8.3.

## 범위와 현재 상태

목표는 `Assets/Scenes/TestLevel.unity`의 구성과 기능을 재현하는 데 필요한 부분만 이식하는 것이다. 프로젝트 이름만을 근거로 네트워크 MMO 서버, 전투, 길드, 상점 시스템을 새로 구현하지 않는다.

원본 조사와 MCP 연결을 완료하고 `/Game/Levels/TestLevel_Ported`에 맵 52개 메시와 충돌, 플레이어 이동·2단 점프·카메라 및 애니메이션을 구현했다. 에디터 빌드와 PIE 자동 동작 검증을 통과했다. NPC 대화, HUD, 체력·피해, FX·오디오는 아직 구현하지 않았다. Unity 원본 씬과 스크립트는 수정하지 않았다. 세부 실행 방법과 검증 한계는 `TestLevel-progress.md`에 기록한다.

Unity MCP로 현재 열린 TestLevel을 확인했다. 편집 모드이고 씬에 저장되지 않은 변경은 없었다. 오브젝트 542개 중 계층상 활성은 389개이며, 누락 스크립트는 0개다. 저장된 씬의 재귀 에셋 의존성은 235개다. 이 수치는 비활성 오브젝트와 사용하지 않는 Animator 상태의 참조도 포함하므로 전부 복사할 목록이 아니다.

루트는 `_deathBox`, `_Platforms`, ` _fx`, `_System`, `Follow Camera_world01_Day`, `Seoyoon`, `NPC_Chick`, `_StylizedLookPreview`다. 전체 씬에는 MeshCollider 52개, MeshRenderer 58개, RectTransform 349개, Button 49개가 있다. 편집 시점 스냅샷이므로 실행 중 생성되는 오브젝트 수는 포함하지 않는다.

## 포팅 대응표

| 우선순위 | 원본과 확인된 동작 | 언리얼 구현 방향 | 범위 기준 |
|---|---|---|---|
| 1 | `_Platforms`, `L_TestLevel_03.prefab`, `all_set.glb` | 레벨, Static Mesh Actor, 충돌 설정 | 실제 배치·크기·재질 슬롯·충돌을 추출 자료와 대조 |
| 1 | `Seoyoon`, `PlayerMoveCC`, 런타임 `PlayerInputAdapter` | Character, CharacterMovement, Enhanced Input | 카메라 기준 이동, 회전, 가속, 2단 점프, 착지 |
| 1 | `SideScrollCamera`, `CameraFaceZoomController` | PlayerCameraManager 또는 전용 카메라 컴포넌트 | 추적, 휠 줌, 우클릭 드래그 회전·높이 조절 |
| 1 | `NPCInteractionPrompt` 및 Presenter/View | NPC Actor, Sphere overlap, UMG | 접근 안내, F 상호작용, 화면 좌표 추적 |
| 1 | 런타임 `NPCConversationMode` | 대화 카메라 상태와 입력 제한 | 플레이어 정지, 두 대상을 담는 구도, ESC 종료 후 상태 복구 |
| 1 | `GoldenOathHudView`, `VirtualJoystickUGUI/Layout` | UMG Widget, 입력 액션 | 체력, 점프 버튼, 조이스틱, 가로·세로 배치 |
| 2 | `PlayerHealth`, `_deathBox/TriggerStayDamage` | 체력 컴포넌트, 낙사 볼륨 | 체력 감소, 무적, 사망, 재시작·리스폰 흐름 |
| 2 | `GameRuleManager`, `UIManager`, `OptionPanel` | GameMode, PlayerController, UI 상태 | 준비·플레이·일시정지·종료 및 필요한 설정만 이식 |
| 2 | Seoyoon Animator, 애니메이션 이벤트 | Animation Blueprint, Anim Notify | 이동·점프·낙하·착지·피격·사망 상태와 FX 호출 |
| 2 | `PlayerFX`, 착지·피격 Addressables | Niagara와 필요 에셋 참조 | 실제 동작에 사용되는 효과만 재구성 |
| 2 | `SoundBoard`, `FMODSoundManager` | 오디오 이벤트 대응표 후 구현 방식 선택 | TestLevel과 플레이어 이벤트만 확인; FMOD 전체 이전은 미확정 |
| 2 | `_StylizedLookPreview`, 조명·재질 | 언리얼 재질, 조명, 후처리 | 원본 화면과 비교해 재구성; Unity 셰이더·라이트맵 직접 복사 불가 |
| 보류 | `RecordGameplay`, `Shadow_TT` | 필요 시 리플레이 기능 | 컴포넌트 존재만으로 기록·재생 전체를 필수로 보지 않음 |
| 보류 | `PlayerSkill_Harden`, `PlayerPassive_Magnet` | 필요 시 별도 능력 컴포넌트 | 씬에 있지만 실제 발동 경로·수집 아이템 사용 확인 필요 |
| 보류 | Enemy AI, 이동 발판, 일반 트랩, 무한맵 | 필요한 경우에만 추가 | 현재 씬의 직접 연결 스크립트에서 확인되지 않음; 무한맵 설정은 false |

`GoldenOathHudView.ShowPreview`, `SelectChatTab`, `PreviewAutoBattle`는 미구현 기능임을 알리는 화면 예시다. 채팅·자동전투·파티·퀘스트 UI를 재현하더라도 서버 통신이나 게임 규칙이 구현된 것으로 간주하지 않는다. NPC 대화도 현재는 카메라 전환과 종료 흐름이며 대화 트리·퀘스트 지급은 확인되지 않았다.

## 정적 목록 밖의 필수 연결

- `PlayerMoveCC.Awake`: `PlayerInputAdapter`, `AnimatorMoveCaller`, `AnimatorEventCaller`를 필요 시 추가한다. 이 코드와 `PlayerInputState`, `AnimatorParams` 등 지원 코드는 정적 에셋 목록만으로 누락될 수 있다.
- `NPCConversationMode.TryBegin`: 카메라에 대화 컴포넌트를 추가한다. Presenter는 `NPCConversationExitPromptView`도 생성한다.
- `ResourcesManager`와 `ObjectPooler`: 착지 FX를 `fxs/` 주소로 로드한다. `fxs/Fx_Landing_01`, `fxs/Fx_Landing_02` 등록과 실제 경로를 확인했다.
- 피격 클립 `P_001_TT_Damage_01`의 `AttachEffect` 이벤트는 `Fx_PC_Hit_01`을 전달한다. `fxs/Fx_PC_Hit_01`도 추가 의존성으로 확인했다.
- `GameRuleManager`에는 `item/startprefab`, `item/exitprefab` 로딩 경로가 있고, 기록 코드에는 `Shadow_TT` 로딩 경로가 있다. 주소 등록은 확인했지만 모든 분기의 실행은 검증하지 않았다.
- `GameRuleManager.Start`가 BGM/환경음 키를 `SND_BGM_TestLevel`, `SND_AMB_TestLevel`로 다시 만든다. 인스펙터의 초기 문자열만 이식해서는 안 된다.
- 시작 시 ItemGold/ItemGem 개수를 재집계한다. 저장된 `totalGold=42`, `collectGoal=1`은 런타임 목표 수의 확정값이 아니다.

6개 동적 주소와 각각의 재귀 의존성은 `TestLevel.runtime-dependencies.json`에 기록했다. 이 목록은 확인한 호출 경로의 후보 집합이며 실행 관찰로 검증한 전체 동적 의존성 폐쇄 집합은 아니다.

## 수치와 변환 주의점

- 플레이어 CharacterController의 로컬 높이 1, 반경 0.3, 중심 Y 0.5, 계단 높이 0.3, 경사 한계 46도를 확인했다. 기본 스케일 1에서 언리얼 캡슐 반높이 50cm, 반경 30cm, 계단 높이 30cm가 비교 시작점이다. 캡슐 중심과 메시 원점을 따로 보정한다.
- NPC 상호작용 SphereCollider 반경은 2.5, 중심 Y는 1이다. 스케일을 반영해 영역을 비교한다.
- 기본 체력은 3, 피격 무적 시간은 3초, 낙사 볼륨 피해는 999다.
- 씬의 점프 설정은 첫 점프 2.3, 두 번째 1.5, 가속 계수 1.6, 중력 9.81이다. 원본은 목표 높이·속도·이동 배율을 혼합하므로 이를 JumpZVelocity에 단순 대입하지 않는다. 높이, 정점 시간, 체공 시간, 공중 이동 거리로 검증한다.
- 원본 기본 이동 속도 필드는 4.5이며 저장 설정과 Animator 값의 영향을 받는다. 450cm/s는 초기 비교값일 뿐 최종 동등성을 보장하지 않는다.
- 좌표 변환 규약은 Unity `(x,y,z)` → Unreal `(z,x,y) × 100`을 제안한다. 임포터의 축·단위 변환과 중복 적용하지 않도록 기준 메시로 먼저 검증한다. 회전은 동일 기저 변환으로 계산하고 Euler 값의 단순 교환을 피한다.
- NPC 원본 월드 위치는 `(32.875,0,-11.732)`다. 위 규약 기준 `(-1173.2,3287.5,0)`cm가 검증용 기준점이다.

## 에셋 이식 기준

맵 원본은 `Assets/_Arts/Map/TestLevel/GLB/all_set.glb`, 플레이어는 `Assets/_Arts/Character/Seoyoon/GLB/Meshy_AI_Seoyoon_biped_Animation_Walking_withSkin.glb`다. NPC는 Chick FBX 계열이다. GLB/FBX를 임포트한 뒤 씬 배치·재질 오버라이드를 별도로 재현한다.

Seoyoon 컨트롤러에는 Seoyoon 전용 클립과 기존 P_001_TT 클립이 함께 연결되어 있다. Unity `.anim`은 언리얼에 그대로 사용할 수 없으므로 원본 애니메이션 파일 확인, 필요한 클립의 변환·베이크, 리타기팅 순서로 검증한다. NPC 컨트롤러가 참조하는 공격·추적 클립은 NPC가 실제 전투 AI라는 근거가 아니다.

Unity `.mat`, ShaderGraph, ParticleSystem, UI 프리팹, 베이크 조명은 언리얼의 대응 자산으로 재구성한다. UI 이미지와 원본 텍스처는 실제 참조 여부에 따라 재사용한다. 현재 비활성이라는 이유만으로 팝업·옵션·대화 종료 UI를 제거하지 않는다.

## MCP 준비 상태

Unity MCP는 원본 프로젝트 연결과 읽기 실행을 검증했다. Unreal MCP는 `http://127.0.0.1:8000/mcp`이며 재시작 후 EditorToolset 및 UMGToolSet 등록과 PIE 제어·에셋 조회·화면 캡처를 확인했다.

로컬 UE 5.8.3의 `EditorToolset`, `UMGToolSet`, `PythonScriptPlugin`을 Editor 대상으로 활성화했다. 앞의 두 플러그인은 엔진에 실험적 기능으로 표시되어 있다. Python 원격 실행은 사용자 승인으로 검증 중에만 루프백 주소와 TTL 0으로 사용하고 종료 시 비활성화한다.

에디터 재시작 후 `list_toolsets`로 등록을 확인하고 실제 스키마를 읽어 레벨·에셋·UI 작업 범위를 검증한다. 필요한 기능이 없는 경우에만 프로젝트 전용 Editor 도구를 보강한다. 전체 Toolset 플러그인을 일괄 활성화하지 않는다.

## 구현 순서와 통과 기준

1. MCP 재연결 및 맵 임포트: 테스트 액터 조회 성공, 맵 스케일·방향·충돌·NPC 위치 비교.
2. 플레이어와 카메라: 이동·2단 점프·착지, 줌·회전, 입력과 UI 클릭 충돌 검증.
3. NPC 상호작용: 범위 진입/이탈, F 대화, 이동 제한, ESC 복귀 시 카메라·입력 복구 검증.
4. HUD: 체력 연동, 점프·조이스틱, 가로/세로 화면, 모달과 일시정지 검증. 미리보기 항목은 미리보기 상태 유지.
5. 체력·낙사·FX·오디오: 피해/무적/사망/리스폰, 애니메이션 이벤트와 동적 에셋 호출 비교.

Unreal 빌드·임포트·PIE 이동 검증은 완료했다. 원본과의 정량적 조작감 비교, 실제 키·마우스 조작 전체 검증, 오디오 뱅크 유효성은 남아 있다. 자동 검증은 입력 API를 호출하므로 물리 키 입력 경로의 검증을 대체하지 않는다.

## 조사 산출물

- `TestLevel.inventory.json`: 오브젝트 경로·배치·프리팹·스크립트와 정적 에셋 의존성.
- `TestLevel.components.json`: 계층 활성 여부, 태그·레이어, 컴포넌트 설정 및 참조 경로.
- `TestLevel.runtime-dependencies.json`: 확인한 동적 주소, 재귀 의존성, 두 Animator의 클립·이벤트.
- `TestLevel.dependencies.csv`: 정적 의존성 경로와 확장자. 전체 자동 복사 목록이 아니다.

JSON의 Unity Editor 직렬화에는 일시적인 instanceID가 포함될 수 있다. 오브젝트 연결은 `references`의 `asset`/`scenePath`를 기준으로 해석하고 instanceID를 언리얼 자산 식별자로 사용하지 않는다. 이 자료는 포팅 조사 자료이며 실행 가능한 변환기는 아니다.
