# ActionRPG 리빌드 키트

**ActionRPG 리빌드 키트는 AI와의 대화를 통해 쌓아 온 게임 기능을 새 PC와 새 AI 세션에서도 재현하고, 그 위에서 개발을 이어가기 위해 만들었습니다.**

용량이 크거나 공유하기 어려운 원본 그래픽은 마네킹과 목업으로 대체합니다. 키트에는 구현 사양, 핵심 코드와 필수 에셋, 목업 생성 도구, 검증 절차를 담았습니다. 가장 중요한 기준은 이동·전투·카메라 같은 게임 기능을 재현하고 직접 확인할 수 있는 것이며, 이를 전달하는 키트의 용량은 가능한 한 작게 유지합니다.

현재 프로젝트는 로컬 플레이용 액션 RPG입니다.

기능 검증용 마네킹과 시험장을 바탕으로 Unreal Engine 프로젝트를 재구축합니다. 여성·남성 네 체형·주민 다섯 종류의 마네킹과 주요 목업 그래픽은 외부 PC에서 생성합니다.

## 외부 PC 필수 설치

- Windows와 PowerShell 7
- Unreal Engine 5.8과 Unreal AutomationTool
- Visual Studio 2022의 MSVC x64 C++ 빌드 도구와 호환 Windows SDK
- Blender **5.2.1**

**필수 프로그램이 설치되어 있지 않거나 실행할 수 없는 PC에서는 프로젝트를 재구축할 수 없습니다.** AI 에이전트에서 키트 폴더를 열고 로컬 터미널에서 위 프로그램을 실행할 수 있어야 합니다.

## 실행

1. 쓰기 가능한 짧은 경로에 ZIP을 풉니다. 예를 들어 `C:/MMO/Kit`을 사용합니다.
2. 키트 폴더를 Codex에서 열고 `PROJECT_REBUILD_PROMPT.md`를 입력합니다. 추천 시작 설정은 GPT-6.2 Astra와 High입니다. 직접 실행하려면 키트 루트의 PowerShell 7에서 다음 명령을 실행합니다.

```powershell
pwsh -NoProfile -File ./Tools/Rebuild.ps1 -EngineRoot 'C:/Program Files/Epic Games/UE_5.8' -Blender 'C:/Program Files/Blender Foundation/Blender 5.2/blender.exe' -Package
```

3. `Output/Windows/ActionRPG.exe`를 실행합니다. 게임을 종료한 뒤 `pwsh -NoProfile -File ./Tools/verify.ps1`로 카메라·입력·가드·그래픽을 검사합니다. 목업 생성 결과는 `Project/Saved/GeneratedKitArt.json`, 시험장 보고는 `Project/Saved/RebuildBootstrap.json`에 있습니다.

카메라 프리셋 저장, 캐릭터 선택, 주민과 지도를 추가로 검사하는 명령입니다.

```powershell
& ./Tools/verify.ps1 -Cases CameraLibrary,Player,Ambient,Map
```

시험장에 처음부터 배치된 벽·나무·지붕·기둥에서 캐릭터 가림 표시를 검사하는 명령입니다.

```powershell
& ./Tools/verify.ps1 -Cases SandboxWall,SandboxTree,SandboxRoof,SandboxColumn1,SandboxColumn2
```

각 구조물에서 끄기·전체 페이드·주변 디더링·주변 컷아웃·실루엣을 차례로 확인합니다. 화면은 패키지의 `ActionRPG/Saved/RealCameraOcclusion`에 저장됩니다.

[전체 기능 검수 체크리스트](GAMEPLAY_QA_CHECKLIST.md)에서 플레이 확인 항목과 원본 맵 또는 별도 장비가 필요한 항목을 확인할 수 있습니다.

기존 애니메이션, 골격 연동, 소켓과 물리 설정, 입력·전투·프리셋·저장 데이터 및 기능에 필요한 소형 UI 에셋을 함께 사용합니다. 기본 미리보기 그림은 단순한 마네킹 실루엣이며, 캐릭터 선택의 확대 미리보기에서는 실제 생성된 마네킹을 사용합니다.
