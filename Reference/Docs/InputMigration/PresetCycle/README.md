# 아트풍·카메라 프리셋 순환 단축키

2026-11-03

| 키 | 동작 |
|---|---|
| F2 | 다음 아트풍 프리셋 |
| F3 | 다음 카메라 프리셋 |

끝까지 가면 첫 항목으로 돌아간다. 사용자 저장 프리셋도 드롭다운의 순서대로 포함한다. 이전 전환 키는 사용자의 최종 요청에 따라 추가하지 않는다. T 화풍 전환을 제거하고 Shift 구르기는 유지한다. 설정 패널을 직접 열어 선택하는 방식도 계속 사용할 수 있다.

## 입력부터 화면까지

1. `/Game/Input/IMC_Development`에 IA_Style=F2, IA_CameraPreset=F3를 저장한다. 기존 IA_Style의 T 매핑은 제거한다. 실제 파일은 create_gameplay_input_assets.py에서 필요한 두 액션만 다시 매핑하고 감사 스크립트로 재확인한다. 전체 구성은 30개 Input Action과 36개 키 매핑, 두 컨텍스트다.
2. GameplayInputProcessor는 실제 매핑 에셋에 등록된 키를 Enhanced Input으로 전달한다. F2·F3를 엔진의 기본 개발용 보기 전환으로 동시에 넘기지 않는다.
3. GameplayInputBindings는 Started에서 한 번 눌린 상태를 기록한다. TestLevelCharacter는 Pressed만 사용하므로 길게 누르거나 키 반복이 와도 추가 전환하지 않는다. 키를 놓고 다시 눌러야 다음 항목으로 넘어간다.
4. F2는 GraphicsSettingsComponent::SelectNextPreset으로 실제 선택 인덱스의 다음 항목을 선택한다. 0~3은 기존 아트풍, 이후는 사용자 아트풍이다. 기존 SelectStyle·SelectUserPreset을 재사용해 미저장 조정값을 보존한다.
5. F3는 HUD에서 CameraSettingsWidget::SelectNextPreset으로 전달한다. A 비교 중이면 실제 표시 중인 첫 기본 프리셋을 기준으로 다음 항목을 선택하고 B로 전환한다. 기존 SelectNamedPreset의 작업값 보관과 전체 설정 적용을 그대로 사용한다.
6. 설정 패널 목록과 상단 두 줄 상태 표시는 같은 선택 상태를 읽는다. F1 도움말의 화면·촬영 탭에 F2·F3를 표시하며 개발·테스트 탭의 옛 T 안내는 제거한다.

## 입력 차단과 보존 범위

콘솔·채팅·프리셋 이름 등 텍스트 편집 중에는 기존 GameplayInputPolicy와 입력 컨텍스트 중단 경로가 전환을 막는다. 도움말·월드맵·색상 편집 중의 게임 입력 차단도 유지한다. 기존 아트풍 순회 캡처용 ToggleStylizedLook 함수는 네 기본 스타일만 비교하던 검증 흐름을 보존하며, 실제 F2 입력은 사용자 항목까지 포함하는 새 순환 경로를 사용한다.

미저장 조정값은 실행 중에 보관한다. 프리셋을 순환했다는 이유로 새 프리셋을 생성하거나 미저장 카메라 값을 파일에 자동 저장하지 않는다. 재실행 후에도 카메라 조정값을 보관하려면 기존 새로 저장·덮어쓰기를 사용한다. 시작 기본값과 A 패키지 기본값은 변경하지 않는다.

## 검증과 읽는 순서

create_gameplay_input_assets.py → GameplayInputBindings의 ActionNames·Receive → TestLevelCharacter의 Style·CameraPreset 분기 → GraphicsSettingsComponent와 CameraSettingsNamedPresets의 SelectNextPreset → InputHelpWidget → TestLevelHUDPresetStatus 순서로 읽는다.

PresetCycleVerification.cpp는 실제 Slate 키 입력으로 전환·키 유지 반복·T 해제·한 바퀴 순환·사용자 항목·미저장 조정값·이름 팝업·콘솔·입력 복귀를 확인한다. Scripts/verify_preset_cycle_package.ps1이 결과와 가로·세로 도움말 캡처를 수집한다. 검증용 그래픽 데이터는 사용자 세션을 읽거나 덮어쓰지 않으며, 카메라 목록은 별도 검증 파일을 사용한다.

## 확인 결과

2026-11-03 실제 Windows 패키지에서 순환 단축키 검사 26개를 통과했다. F2·F3와 반복 키, T 제거, 사용자 항목 순환, 편집값 보관, 이름 입력·콘솔 차단, 종료 후 입력 복귀와 상단 표시를 확인했다. 가로·세로 도움말 캡처는 Verification에 보관한다. 전체 입력 에셋 30개·매핑 36개는 별도 명령줄 에디터에서 다시 로드해 정의와 일치함을 확인했다.
