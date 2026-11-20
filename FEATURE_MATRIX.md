# 재구축 기능과 확인 순서

이 키트의 기능 기준은 포함된 최신 소스·설정·데이터다. 아래는 누락 방지 목록이며 아직 외부 환경 전체 검사에 합격했다는 뜻이 아니다.

| 순서 | 기능 | 코드 읽는 출발점 | 합격 기준 |
|---|---|---|---|
| 0 | F12 입력 모드 | GameplayInputProcessor, GameplayInputBindings, InputModeVerificationComponent | 시작은 게임 입력, 게임·엔진 F키 분리, 표시 복원, 키 유지·모달 차단, Development 디버그 표시 지원 |
| 1 | 이동·점프·회피·주목 | TestLevelCharacter, GameplayInputBindings, CharacterDodgeComponent, CharacterTargetingComponent | 카메라 기준 이동·구르기·주목·대상 전환·점프와 포커스 복귀 |
| 1-1 | 플레이어·체형 선택 | PlayerAppearanceComponent, PlayerCharacterProfile, PlayerCharacterSelectionWidget | 여성/남성 네 체형·비동기 미리보기·적용/취소·저장 복원·상태 유지·남성 이동·전투 모션 |
| 1-2 | 마네킹 외형 | MannequinAppearanceSubsystem, MannequinEditorLibrary, mannequin-meshes.json | 게임 F4 왕복, 언리얼 F4 조명 유지, 자세 유지, 키트의 열 가지 기본 목업, 무기·착석·보조 모션 확인 |
| 2 | 전투·가드·킥·무기·판정 | CharacterCombatComponent, CharacterGuardComponent, CombatHitDetectionComponent, WeaponPresentationComponent | 정면 방어, 방향 고정과 카메라 기준 이동, 공격 유지/추가 입력 2타, 타격·피해·회수·무기 부착 |
| 3 | 훈련·의뢰 | TrainingDummyActor, QuestProgressComponent | 콤보·후방 공격·주목 퀵스텝 판정과 의뢰 진행 |
| 4 | 카메라 | CameraSettingsWidget, CameraNamedPresets, CameraVisibilityRecovery | 10개 프리셋·기본값·A/B·파일·이름·미저장 조정·우클릭 축 잠금·F3, 내부 진입 방지 기본 OFF |
| 5 | 가림·실루엣 | CameraOcclusionComponent, CameraTreeSilhouette | 가림 전용 재질·나무 자료 연결 후 가림에서만 표시, 점멸 재발 여부, ON 자동 거리 완화 |
| 6 | 그래픽 | GraphicsSettingsComponent, GraphicsSettingsParameters, TestLevelCharacter 스타일 처리 | 네 아트 프리셋·세부 수치 연결·프리셋 전환 후 조정값 유지·F2 |
| 7 | TOD·컬러·생활 조명 | WorldTimeSubsystem, TimeOfDayController, TimeOfDayProfile, TODColorPickerWidget | 시작 재생·새벽/노을 구별·RGB/HEX·A/B·수면 거품·밤 등불·자정 후 창문 소등 |
| 8 | 날씨 | WeatherPresentationComponent, WeatherFieldVerification | 비의 낙하 방향, 눈의 월드 기준 이동, 지붕 차단·바람·강도·표면·소리 설정 |
| 9 | 수면·잠김 | WaterInteractionComponent, WadingMovementComponent, WaterContactProfile | 비·눈 수면 반응·발 접촉 동기화·깊이별 크기·감속·도약/착지/공격/회피 물튀김 |
| 10 | 지도 | LocalMapSubsystem, RegionMapWidget, WorldMapWidget | 지도 클릭·M·북쪽 고정/화면 방위·이동 방향 화살표·목적지·주민·훈련 표식 |
| 11 | 주민 | AmbientNpcActor, IdleVariationComponent | 접근 인사·고개 끄덕임·손인사·앉기·발차기와 기존 모션 타이밍 |
| 12 | HUD·도움말·촬영 | TestLevelHUDWidget, InputHelpWidget, ScreenshotModeComponent | 가로/세로 배치·크기 상한·조이스틱·공격·F1 도움말·F8 회전·F10 숨김·F7 촬영·Esc 복귀 |
| 13 | 저장·내보내기·빌드 | 각 SettingsPreset 및 NamedPresets, Config | 설정 왕복·잘못된 파일 거부·패널 닫기 후 조작·새 실행에서 사용자 프리셋 보존 |

참고 기획의 직업·경제·길드·대륙 콘텐츠 전체나 서버 MMO는 현행 구현 범위로 간주하지 않는다. 원본 레벨의 지형과 충돌 수정 이력은 참고로 보존하되, 그 배치를 시험장에 그대로 복제하지 않는다.


## 도약 초반 개선 — 2026-11-06

일반·2단 점프 입력 직후 상승하며 도약 초반 클립을 0.18초로 재생한다. 공중 유지·착지·구르기 및 물리 궤적은 유지한다. Docs/Characters/JumpTiming의 에셋·패키지 검사와 실제 리소스 연결을 구분해 확인한다.


## 점프 자세 보완 — 2026-11-06

도약 속도뿐 아니라 도약 초반의 다리 펴기와 가볍게 굽힌 공중 자세를 유지한다. 실제 메시의 무릎 각도·몸통·시선 및 일반·2단 점프 화면을 확인한다. Docs/Characters/JumpPosture가 최신 검수이며 이전 JumpTiming은 속도 변경 이력이다.


## 공중 자세의 최종 기준 — 2026-11-06

도약 준비의 빠른 펴기와 공중 다리 접기를 함께 보존한다. 공중에서 다리를 거의 편 대기처럼 보이는 상태는 합격으로 간주하지 않는다. 원본 모션의 비대칭 다리 접기와 발 방향을 복원한다.


## 남성 상승·착지 팔 연결 — 2026-11-06

남성 네 체형에서 상승하며 벌림→공중 유지→착지하며 회수→대기 복귀를 확인한다. 착지 순간에 새로 팔을 벌리지 않으며 공중 다리 접기와 빠른 도약을 유지한다. 실제 메시 각도·화면은 Docs/Characters/Male/JumpArms에 보관한다.


## 캐릭터 가림 표시 선택 · 2026-11-16

켜고 끄기와 네 표시 방식, 방식별 설정, 원근·직교 시점, 이전 JSON 변환과 A/B 비교를 검사한다. 지원 나무에서는 가린 인스턴스만 반응하고 방식 전환 시 이전 데이터가 복구되는지도 확인한다.

앱 시작 기본값은 실루엣이다. 실제 MainSet31 성벽에서 `-CaptureRealOcclusion`으로 꺼짐과 네 방식의 결과를 비교한다.

경량판은 `Tools/verify.ps1 -Cases SandboxWall,SandboxTree,SandboxRoof,SandboxColumn1,SandboxColumn2`로 시험장에 저장된 구조물을 직접 검사한다. 재질의 마스크 렌더링 연결, 모드 전환에 따른 가림 상태, 실제 화면 다섯 장을 구조물마다 확인한다.
