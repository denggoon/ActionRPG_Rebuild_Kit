# 목업과 실제 리소스 교체 규격

## 선택 가능한 플레이어

- 위드 네 체형과 주민 다섯 종류의 제작 시트와 편집용 Blender 모델은 `Project/SourceArt/Characters/MannequinAtlas`에 있다. 파츠의 기준 자세와 뼈 이름을 담은 게임용 자료는 `Project/Scripts/Characters/MannequinParts`에 있다. 외부 환경에서는 함께 제공하는 스켈레탈 메시를 바로 사용한다.

- 열 종류 마네킹은 원본 기준 자세와 골격·소켓·물리 연결을 유지한다. 에셋 경로 대응은 mannequin-meshes.json을 참고한다. 원본 아트 복원 시 기존 경로에 실제 메시를 복원하고, DefaultGame.ini의 `[MMO.CharacterPresentation]`에서 `MannequinOnly=False`로 바꾸면 게임의 F4 외형 전환을 다시 사용할 수 있다. 마네킹의 옷·머리는 움직임 확인용이며 실제 의상의 세밀한 관통은 원본 모델로 검증한다.

- `/Game/Characters/With/Profiles/DA_Player_Seoyoon`, `DA_Player_With_3_5`, `DA_Player_With_4_0`, `DA_Player_With_4_3`, `DA_Player_With_4_5`는 런타임 소프트 참조의 진입점이다. 키트에서 프로필과 그 하드 의존성을 보존한다.
- 같은 이름의 본이 있어도 다른 체형의 기준 자세를 공유한다고 가정하지 않는다. 프로필의 메시·AnimClass·모든 몽타주·블렌드스페이스 골격은 일치해야 한다. 위드 이동은 Male Locomotion Pack, 전투는 공통 동작을 체형별로 베이크한 결과다.
- 대체 모델의 전체 키는 현재 메시 기준 172cm, 표시 배율 1.6, 발바닥 기준 상대 Z=-138cm다. 원본 위드의 등신 비율을 임의로 변형하지 않는다. 캡슐은 기존 플레이어의 크기를 유지한다.
- 손잡이의 손바닥 위치·축·간격은 CharacterAttackSet과 ABP의 GarmentHinge 그립 값이 같아야 한다. GuardHandGrip은 선택적인 손 쥐기 모프다. 짧은 의상에 서윤의 Robe/Hair 체인을 붙이지 않는다.
- 새 모델의 발바닥 보정값과 허리 기준을 갱신하고 이동 클립의 WaterFootLeft/Right 알림을 실제 접지 구간에 맞춘다. 리소스를 바꾼 뒤 VerifyPlayerAppearance와 수면 검사를 별도로 실행한다.

- 기능 소스는 Project/Source, 원본 설정은 Project/Config에 있다. 원본 개발용 Scripts는 참고 자료이며 외부 환경에서 무작정 일괄 실행하지 않는다. 외부용 진입점은 Tools/rebuild.ps1이다.
- PC·주민의 골격과 모션 연결은 기능 손실을 줄이려고 필수 의존성을 함께 보존한다. 이 초기 키트는 모든 캐릭터를 저용량 목업으로 자동 변환하는 도구가 아니다. 원본 배경과 대량 검증 이미지를 제외하고 시험장만 생성한다. 별도 리소스를 배포할 경우 각 리소스의 사용·재배포 권리를 확인한다.
- PC는 BP_Seoyoon의 컴포넌트·설정 데이터 연결을 유지한다. 새 캐릭터는 골격, 애니메이션 블루프린트, 본 이름, 손 소켓, 무기 잡기 변환, 의상 보정 대상 본을 맞추거나 리타게팅한다. 수면 발 접촉은 AnimNotify_WaterFootContact와 좌우 발 알림을 보존한다.
- 공격·가드·킥·회피·주목은 Montage·슬롯·상하체 레이어·시작/판정/입력 예약/회수 시점이 함께 동작한다. 새 모션을 넣을 때 데이터 에셋과 알림을 같이 이식한다. 타이밍을 단순 재생 시간만으로 대체하지 않는다.
- 키트가 제외한 미리보기 메시·텍스처 참조는 Specification/asset-selection.json의 soft_references에 기록한다. 실행에 필요한 SoftObjectPtr와 단순 편집기 preview 참조를 실제 코드·에셋 로딩 로그로 구분해 보충한다.
- 시험 수면은 /Game/Environment/Water/DA_RebuildSandbox다. 실제 레벨에서는 DA_레벨명 규칙으로 수면 삼각형·효과 재질·프로필을 등록한다. 수면 표현과 실제 지면 깊이를 별도로 구성하고 발목/허리 깊이 시험 지점을 만든다.
- 새 맵에는 /Game/UI/Maps/DA_레벨명 자료와 해당 지형에서 생성한 지도 이미지를 연결한다. 기본 단색 시험 이미지는 탐색 기능의 좌표 연결용이며 완성된 지형 지도는 아니다. WorldMapEditorLibrary의 베이크로 교체한다.
- TOD에는 태양·주변광·하늘·안개·포스트프로세스와 프로필이 필요하다. 새 등불·화로·집 창문은 재질 발광 매개변수와 명시적인 제어기 목록으로 연결한다. 창문 소등·등불 4면·화로 고정은 모형의 재질과 구조도 확인한다.
- 카툰·지형색·물가 거품 색은 대응하는 재질 매개변수가 필요하다. 설정 패널을 표시하는 것만으로 지원하지 않는 새 재질에 효과가 적용됐다고 간주하지 않는다. TimeOfDayColors, GraphicsSettingsParameters, 실제 셰이더 수식을 함께 확인한다.
- 가림 지원은 Camera 채널 응답·실제 충돌·가림용 재질 Custom Primitive Data·Custom Depth/Stencil과 나무 프로필의 연결을 확인한다. 메시 내부가 비어 있는 문제를 충돌 완화만으로 해결했다고 주장하지 않는다.
- 목업 배경은 큐브·평면·구체이며 실제 배경을 넣기 전 기능 검사용이다. 거품·식생·야간 창문 등 목업 생성에서 단순화한 표현은 시작 프롬프트의 후속 검증 단계에서 보충한다.
- 원본 배경에는 편집기용 Fab·Tripo 도구의 제작 이력이 있지만 키트의 런타임 기능을 위해 그 플러그인을 필수로 요구하지 않는다. 포함된 코드와 에셋이 실제로 추가 모듈을 요구하면 로그 근거를 기록한다.

- Manifest의 source_adaptations는 검사 전용 사본 변경 목록이다. RebuildTimingOnly는 가드 검사의 PNG 저장만 분리한다. 원본 가드·킥·IK와 합격 기준을 수정하는 플래그가 아니다.


## 위드 Idle 자세 보정 — 2026-11-06

베이크된 Idle 에셋에는 상부 척추·목·머리의 자세 보정이 포함된다. 재생성 시 Scripts/Characters/correct_with_idle_posture.py의 correct_idle을 호출한다. main은 보정 전 Male Idle에서 먼저 재생성하므로 반복 실행해도 보정이 누적되지 않는다. 다른 모션이나 전체 골격에 회전 보정을 일괄 적용하지 않는다. 목 축·머리 정면 축은 새 모델에 맞게 다시 확인해야 한다.


## 캐릭터별 체형 등록과 단축키 — 2026-11-06

F5·F6는 IA_SeoyoonBody·IA_WithBody이며 IMC_Development에 연결한다. GameplayInputBindings의 액션 이름·열거 순서를 함께 유지한다. GetBodyProfile은 _profiles에 등록된 DA_Player_Seoyoon_3_5/4_0/4_3과 DA_Player_With_3_5/4_0/4_3/4_5 이름을 체형에 매핑한다. 기존 서윤 4.5등신은 DA_Player_Seoyoon을 사용한다. 없는 체형의 프로필을 미리 등록하지 않는다. 새 모델에는 독립 골격·모션·접지·손잡이·재질·썸네일을 연결하고 저장 ID를 유지한다. 동일 이름의 빈 프로필만 추가하는 것은 모델 지원이 아니다.


## F12 입력 모드 — 2026-11-06

GameplayInputProcessor가 네이티브 디버그 배정을 보관하고 중복 실행을 차단한다. F12는 별도 Input Action이 없는 공통 키이며 기본 상태는 GameplayInputBindings의 false다. InputHelpWidget의 F12 안내를 함께 유지한다. DefaultInput.ini의 F1 기본 배정은 언리얼 모드용으로 보존한다. DefaultEngine.ini의 r.ForceDebugViewModes=1은 현재 Windows Development 패키지의 F1·F2·F4를 위해 필요하다. Shipping/Test의 실행 제한은 유지하며 실제 표시 검사는 -VerifyInputModes로 수행한다. 키트 파일 무결성과 독립 재구축 검증은 구분한다.


## 도약 클립 속도 — 2026-11-06

현재 5개 플레이어 프로필의 JumpStart는 자세 키를 보존하고 RateScale=클립 길이/0.18로 설정한다. Fall·Landing과 물리 점프 값은 유지한다. 생성 시 Scripts/Characters/retime_jump_start.py의 configure를 호출한다. 새 모델에서는 실제 상태 전환·접지·일반/2단 점프를 다시 검사한다. 목업의 동작 외형이 원본과 같다고 간주하지 않는다.


## 도약·공중 자세 보정 — 2026-11-06

속도 단축만으로는 충분하지 않다. 원본 리타깃에서 JumpStart/Fall을 다시 베이크하고 correct_jump_posture.py의 correct_pair를 한 번 호출한다. 현재 도약 무릎은 약 35→10→20도, Fall은 약 20도이며 몸통·시선·팔을 함께 연결한다. 다리 길이와 메시 스케일 및 물리 입력은 유지한다. 교체 모델에서 축·본 이름·공중 자세·착지를 다시 검수한다.


## 공중 다리 접기 복원 — 2026-11-06

앞선 공중 무릎 약 20도 보정은 폐기한다. 도약 약 0.07초까지 빠르게 펴고 0.095~0.18초에 원본 공중 자세의 허벅지·정강이·발·발끝 방향으로 이어간다. 상체·골반을 다시 웅크리지 않는다. 새 원본 모션의 공중 자세에 맞춰 재검수한다.


## 위드 점프 팔 연결 — 2026-11-06

correct_with_jump_arms.py의 configure를 도약·공중·착지·Idle에 적용한다. 기존 점프 자세 베이크 뒤 수행한다. 상승 0.18초에 약 58도까지 벌리고 공중 유지 후 착지 0.30초 동안 회수한다. 다리·몸통·시선과 물리 입력은 유지한다. 교체 골격은 팔의 좌우·축·부모와 손목을 다시 검수한다.


## 캐릭터 가림 표시 재질 · 2026-11-16

가림 대상 마스터 재질은 configure_camera_occlusion_display.py에서 CameraOcclusionMaskV2 마스크에 연결한다. 기존 Opacity Mask를 곱한다. Custom Primitive Data 24~30과 지원 인스턴스의 임시 사용자 데이터 0을 사용한다. 교체 에셋에서는 머티리얼 도메인·기존 슬롯·수관 프로필과 실제 화면을 확인한다.

성벽과 암벽에 적용하는 인스턴스는 실행 시 Masked를 사용해야 한다. 교체할 때 부모 그래프와 각 인스턴스의 실제 블렌드 모드를 함께 확인한다.

MainSet31 보정 대상은 `Scripts/camera_occlusion_mainset31_instances.json`을 참고한다. 대체 레벨에 원본 건물·지붕·발광 소품을 연결할 때 `-CaptureRealOcclusion -AuditRealOcclusion`으로 실제 재질 설정을 출력하고 대표 구조물 앞에서 화면을 비교한다.
