# ActionRPG 리빌드 키트

**AI와 함께 만든 로컬 액션 RPG를 새 PC나 새 AI 세션에서도 다시 빌드하고, 기능을 검증하며 개발을 이어갈 수 있도록 만든 키트입니다.**

공유 ZIP의 크기를 **239.44 MiB에서 약 12.30 MiB로 약 95% 줄였습니다.** 주요 캐릭터 외형과 원본 월드는 마네킹과 시험장으로 대체했습니다. 이동·전투·카메라를 재현하는 데 필요한 코드, 설정, 골격·모션과 일부 기능용 에셋을 담았습니다. 마네킹과 시험장은 재구축 과정에서 생성합니다.

[재구축 시작 안내](PROJECT_REBUILD_PROMPT.md) · [기능 목록](FEATURE_MATRIX.md) · [검수 체크리스트](GAMEPLAY_QA_CHECKLIST.md)

## AI와 작업한 방식

- **제가 맡은 일**은 플레이 요구사항을 정하고 본게임과 키트 실행본을 직접 검수하는 것이었습니다. 화면이나 조작이 의도와 다르면 스크린샷으로 문제 위치를 짚고 수정 범위와 확인할 조건을 구체화했습니다.
- **AI와 진행한 일**은 사양을 코드와 에셋에 반영하고, 마네킹·시험장 생성과 Windows 패키징, 기능 검사를 자동화하는 것이었습니다.

초기 키트의 시험장에서는 벽 뒤 캐릭터의 실루엣만 보였고 페이드·디더링·컷아웃은 표시되지 않았습니다. 문제 화면을 기준으로 목업 재질에도 가림 마스크를 연결하도록 생성 절차를 수정했습니다. 수정한 빌드에서 벽·나무·지붕·기둥의 가림 표시를 확인했습니다.

## 실행으로 확인한 결과

2026년 11월 23일 검증에서는 같은 Windows PC의 별도 폴더에 키트를 풀어 마네킹과 시험장을 생성하고, `ActionRPG.exe`를 패키징해 실행했습니다.

| 검사 | 결과 |
| --- | ---: |
| 입력과 카메라 프리셋 순환 | 26/26 |
| 카메라 가림 동작 | 103/103 |
| 시험장 벽의 가림 표시 | 5/5 |

이 표는 해당 키트 빌드에서 재실행한 범위입니다. 다른 물리 PC에서의 재구축과 전체 기능 검증은 남아 있습니다. 기능별 확인 방법과 시험장 범위는 [검수 체크리스트](GAMEPLAY_QA_CHECKLIST.md)에 있습니다.

## 재구축과 실행

필수 도구를 설치하고 실행할 수 있는 Windows PC가 필요합니다.

- PowerShell 7
- Unreal Engine 5.8과 Unreal AutomationTool
- Visual Studio 2022의 MSVC x64 C++ 빌드 도구와 호환 Windows SDK
- Blender **5.2.1 이상**. 마네킹 파츠의 기준 해시는 5.2.1로 검증했습니다. 상위 버전에서도 생성된 파츠를 같은 해시로 검사합니다.

1. `C:/ActionRPG/Kit`처럼 쓰기 가능한 짧은 경로에 키트를 풉니다.
2. 아래 명령을 키트 루트에서 실행합니다. 설치 경로가 다르면 `-EngineRoot`와 `-Blender` 값을 바꿉니다. Codex로 진행하려면 터미널 실행이 가능한 환경에서 키트 폴더를 열고 [재구축 시작 안내](PROJECT_REBUILD_PROMPT.md)를 전달합니다.

   ```powershell
   pwsh -NoProfile -File ./Tools/Rebuild.ps1 -EngineRoot 'C:/Program Files/Epic Games/UE_5.8' -Blender 'C:/Program Files/Blender Foundation/Blender 5.2/blender.exe' -Package
   ```

3. `Output/Windows/ActionRPG.exe`를 실행합니다. 마네킹·목업 생성 결과는 `Project/Saved/GeneratedKitArt.json`, 시험장 생성 결과는 `Project/Saved/RebuildBootstrap.json`에 기록됩니다.

캐릭터 선택 화면의 기본 미리보기에는 단순한 실루엣이 표시됩니다. 확대 미리보기로 실제 생성된 마네킹을 확인할 수 있습니다.

## 검증 명령

게임을 종료한 뒤 키트 루트에서 실행합니다. 위 표의 세 검사를 다시 실행하는 명령입니다.

```powershell
& ./Tools/verify.ps1 -Cases Input,Camera,SandboxWall
```

기본 검사 명령은 카메라·입력·가드·그래픽을 확인합니다.

```powershell
& ./Tools/verify.ps1
```

시험장 구조물별 가림 표시와 사용자 프리셋 저장·캐릭터 선택·주민·지도도 검사할 수 있습니다.

```powershell
& ./Tools/verify.ps1 -Cases SandboxWall,SandboxTree,SandboxRoof,SandboxColumn1,SandboxColumn2
& ./Tools/verify.ps1 -Cases CameraLibrary,Player,Ambient,Map
```

검사 요약은 키트 루트의 `Verification/`에 저장됩니다.

구조물별 캡처를 만들려면 `Rebuild.ps1 -Package`로 Windows 실행 파일을 만든 뒤 위의 `SandboxWall` 등 구조물 검사를 실행합니다. 이 검사는 끄기·전체 페이드·주변 디더링·주변 컷아웃·실루엣 화면을 차례로 저장합니다.

- 기본 위치에 패키징한 경우, 키트 루트 기준 `Output/Windows/ActionRPG/Saved/RealCameraOcclusion/`에 저장됩니다. 예를 들어 벽 캡처는 그 아래 `RebuildOcclusionWall/Mode-0.png`부터 `Mode-4.png`까지입니다.
- `verify.ps1 -PackageDirectory`로 다른 패키지 폴더를 지정한 경우에는 그 폴더 아래 `ActionRPG/Saved/RealCameraOcclusion/`에 저장됩니다.
