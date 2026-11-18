# HUD 편집 안내

메인 HUD는 UMG를 사용한다. 화면 배치는 `/Game/UI/HUD/WBP_GameHUD`의 Widget Blueprint에 저장하고, 의뢰·주목·입력·체력 등 기능은 부모 C++ 클래스 `TestLevelHUDWidget`에서 연결한다.

## 디자이너의 작업 순서

1. Unreal Editor의 콘텐츠 브라우저에서 `Content/UI/HUD/WBP_GameHUD`를 연다.
2. Designer 탭에서 위젯을 선택하고 위치·앵커·크기·색·글꼴·이미지·버튼 스타일을 수정한다.
3. Compile과 Save를 누르고 MainSet_MMO에서 플레이해 확인한다. 배치 변경만으로 C++를 다시 컴파일할 필요는 없다.
4. 가로 화면은 기존 2340 디자인 단위를 기준으로 구성한다. 세로 화면에서는 별도 배치 규칙이 위치·크기·일부 글꼴과 색을 적용하며, 가로로 돌아오면 에셋 상태를 복원한다. 세로 규칙과 기준 시안은 [세로 HUD 안내](PORTRAIT_HUD.md)를 참고한다.

## 구성

| 에셋·위젯 | 역할 |
|---|---|
| `WBP_GameHUD` | 실제 게임이 생성하는 메인 HUD |
| `HudScale / DesignSize / HudRoot` | 전체 스케일과 디자인 크기, 루트 패널 |
| `Panel_QuestPanel / QuestButton0 / QuestText0` | 의뢰 패널과 수락·완료 버튼 |
| `QuestButton1` | 기록 저장 실패 시 재시도 버튼 |
| `TargetButton0~2 / TargetText0~2` | 주목·다음 표적·모드 버튼 |
| `Joystick / JoystickHandle` | 가상 이동 조작 |
| `F_NanumGothic` | 한글 글꼴 에셋 |
| `DT_HudRichText` | 채팅 등 리치 텍스트의 기본·금색 스타일 |

원본 UI 패널 이름은 `Panel_` 뒤에 경로를 붙이고 `/`를 `__`로 치환했다. 예를 들어 `PlayerPanel/HealthValue`는 `Panel_PlayerPanel__HealthValue`, 해당 텍스트는 `Text_PlayerPanel__HealthValue`다.

## 기능 연결을 보존할 때 주의할 점

- 기능이 연결된 위젯의 이름·타입은 유지한다. 이동·색상 변경은 가능하지만 이름 변경·삭제·타입 변경에는 C++ 연결부 수정이 필요하다. 장식 위젯은 추가할 수 있다.
- 의뢰 진행도, 체력, 주목 안내, 그래픽 상태, 팝업 문구·표시 여부는 게임 상태로 갱신한다. 디자이너는 글꼴·색·크기·위치를 편집하며, 런타임 문구 자체의 변경은 기능 코드나 의뢰 데이터에서 한다.
- 버튼 클릭은 C++에서 연결한다. 같은 기능을 Blueprint OnClicked에도 중복 연결하지 않는다.
- 주목 표식 위치, 체력 Fill 비율, 조이스틱 손잡이 위치는 기능상 런타임에 바뀐다. 가로의 일반 패널 위치·위젯 스타일은 에셋 값을 유지하며, 세로는 별도 배치 규칙이 적용된다.
- 가로 조이스틱의 기본 영역은 210×210이다. 입력 중심과 반경은 실제 위젯 크기에서 계산하므로 세로 전용 크기로 바뀌어도 표시와 입력 범위가 함께 바뀐다.
- `prepare_designer_hud.py`는 최초 배치 이전 도구다. 기존 `WBP_GameHUD`가 있으면 재생성하지 않으므로 디자이너 수정값을 덮어쓰지 않는다.

## 방식 선택의 판단

카메라 설정창은 별도 `/Game/UI/HUD/WBP_CameraSettings`에서 편집한다. 연결에 필요한 이름과 조정 항목은 [카메라 설정창 안내](CAMERA_SETTINGS_PANEL.md)를 참고한다.

기존 구현도 UMG 위젯을 사용했지만, Unity UI 계층과 앵커를 추출해 C++에서 생성했다. 원본 이식에는 재현성과 자동화가 유용했으나 외부 디자이너가 배치를 편집하기 어려웠다.

현재는 화면 배치·스타일을 Widget Blueprint에서 관리하고 기능을 C++에 두는 혼합 구조다. 편집과 미리보기가 쉬워지며 UI 배치 수정 때 C++ 컴파일이 필요 없다. 대신 `.uasset`의 변경 비교·충돌 해결은 소스 코드보다 어렵고, 위젯 이름과 기능 연결의 계약을 관리해야 한다.

UMG의 Designer 사용 자체로 큰 성능 하락이 생긴다고 볼 근거는 없다. 실제 비용은 위젯 수·계층·레이아웃 변경·틱·속성 바인딩·그리기에서 발생한다. 의뢰는 이벤트로 갱신하며, 주목 표식·조이스틱처럼 매 프레임 위치 갱신이 필요한 부분만 기존 처리를 유지한다. 변경한 UI의 성능은 실제 화면에서 측정해야 한다.

참고: [Epic UMG Designer 안내](https://dev.epicgames.com/documentation/en-us/unreal-engine/umg-ui-designer-quick-start-guide-in-unreal-engine), [UMG 최적화 지침](https://dev.epicgames.com/documentation/en-us/unreal-engine/optimization-guidelines-for-umg-in-unreal-engine).

에셋 복사본의 버튼 위치·텍스트 글꼴 크기·글자 색을 바꾸고 런타임 초기화 후 유지되는지 검사했다. 실제 패키지에서도 이 Widget Blueprint를 사용해 의뢰·주목·회피·타격 검사를 통과했다. 검사 기록은 `designer-edits-verification.json`과 `Docs/Quests/Training/`에 보관한다.
