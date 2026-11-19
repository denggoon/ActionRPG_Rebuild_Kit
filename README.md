# MMO 리빌드 키트 시작하기

이 키트로 다른 Windows PC에서 MMO 프로젝트를 빌드하고, `RebuildSandbox` 시험장에서 캐릭터와 게임 기능을 확인할 수 있습니다. 서윤·위드·주민은 경량 마네킹을 기본 외형으로 사용합니다. 원본 배포판의 대형 배경은 키트에서 빠져 있으며, 시험장의 지형·조명·미니맵은 기능 확인용입니다.

## 1. 새 PC에 준비하기

1. `MMO_REBUILD_KIT.zip`을 풀거나 키트 폴더 전체를 복사하세요. Git에서 받는 경우에도 프로젝트를 포함한 저장소 전체를 받으세요. 작업 폴더를 열었을 때 `README.md`, `Manifest.json`, `Project`, `Tools`, `Specification`이 같은 위치에 보여야 합니다. 예시 경로는 `C:\Projects\MMO_REBUILD_KIT`입니다.
2. Windows에 **Unreal Engine 5.8**, **Visual Studio 2022**의 **C++를 사용한 게임 개발** 워크로드(MSVC x64 빌드 도구 및 Windows SDK 포함), **PowerShell 7**을 준비하세요. 빌드와 패키징에 사용할 엔진 설치 폴더를 확인하세요. 기본 설치 예시는 `C:\Program Files\Epic Games\UE_5.8`이며, 폴더 안에 `Engine`이 있어야 합니다.
3. 받은 ZIP은 보관하고, 압축을 푼 작업 사본에서 빌드하세요. 빌드와 시험장 생성 과정에서 `Project` 아래에 파일이 추가됩니다.

## 2. Codex 또는 Claude로 시작하기

1. **키트 폴더 전체를 작업 폴더로 연 상태**에서 새 채팅을 시작하세요. 작업 도구가 로컬 파일을 읽고 터미널을 실행할 수 있어야 합니다.
2. 키트 루트의 `PROJECT_REBUILD_PROMPT.md`를 열어 본문 전체를 새 채팅에 붙여넣으세요. UE 5.8을 다른 위치에 설치했다면 실제 경로도 함께 알려주세요. 프롬프트가 참조하는 소스, 설정, 에셋을 사용하므로 폴더 구조를 유지하세요.
3. 작업이 중단되면 같은 작업 폴더를 새 채팅에서 열고, 시작 프롬프트와 함께 `PROJECT_STATE.md`를 읽고 이어가도록 요청하세요. 이 파일은 에이전트가 완료 단계, 실패한 검사, 로그 위치를 기록하는 데 사용합니다.

### 권장 에이전트와 추론 수준

**처음부터 빌드·패키징·기능 확인까지 한 에이전트에 맡긴다면 Codex의 GPT-6.2 Astra와 `High`를 권장합니다.** 외부 PC에서는 설치 경로와 SDK부터 언리얼 C++ 모듈, 에셋 참조, 패키지 실행 결과까지 함께 확인해야 할 수 있습니다. 모델 이름과 설정은 계정 및 클라이언트에서 제공하는 항목을 기준으로 선택하세요. [Codex 모델 안내](https://learn.chatgpt.com/docs/models)

| 상황 | Codex | Claude Code |
| --- | --- | --- |
| 새 PC에서 처음부터 기능 검증까지 진행 | **GPT-6.2 Astra · `High`** | **Claude Opus 5.5 · `high`** |
| 비용을 아끼며 첫 빌드와 시험장 생성 진행 | GPT-6.2 Sol · `High` | Claude Sonnet 5.5 · `high` |
| 이미 성공한 빌드 재실행 또는 비교할 로그가 명확한 작업 | GPT-6.2 Sol · `Medium` | Claude Sonnet 5.5 · `medium` |
| 원인을 찾기 어려운 패키징 실패나 여러 모듈에 걸친 에셋 참조 오류 | GPT-6.2 Astra · `Extra High` (`xhigh`) | Claude Opus 5.5 · `xhigh` |

Codex 앱에서는 모델과 추론 수준을 선택하고, Codex CLI에서는 `/model`에서 조정하세요. Claude Code에서는 `/model`로 모델을 선택하고 `/effort high`로 시작하세요. 높은 단계는 특정 오류의 로그와 재현 절차를 확보한 뒤 해당 진단에 쓰면 비용과 대기 시간을 줄일 수 있습니다. [Codex 모델 설정](https://learn.chatgpt.com/docs/models) · [Claude Code 모델과 추론 설정](https://code.claude.com/docs/en/model-config)

다른 에이전트를 사용할 때도 Windows의 키트 폴더를 읽고 편집하며, 로컬 PowerShell과 UE 5.8 빌드 도구를 실행해 결과를 확인할 수 있어야 합니다. 위 설정은 이 키트의 작업 범위에 맞춘 시작값입니다. 재현 결과는 실제 빌드와 기능 검사 기록으로 판단하세요.

## 3. 직접 빌드하고 실행하기

### 받은 파일 확인

키트 루트에서 PowerShell 7을 열고, 첫 빌드 전에 `Manifest.json`에 기록된 파일을 확인합니다. `누락 또는 변경된 파일`이 나오면 해당 경로를 확인하고 배포본에서 파일을 다시 받으세요.

```powershell
$manifest = Get-Content -LiteralPath .\Manifest.json -Raw | ConvertFrom-Json -AsHashtable
$different = @(foreach ($entry in $manifest.files.GetEnumerator()) {
    if (!(Test-Path -LiteralPath $entry.Key -PathType Leaf) -or
        (Get-FileHash -LiteralPath $entry.Key -Algorithm SHA256).Hash -ne $entry.Value.sha256) {
        $entry.Key
    }
})
if ($different.Count) { throw ('누락 또는 변경된 파일 ' + ($different -join ', ')) }
'키트 파일 무결성 확인 완료'
```

### 에디터에서 시험장 열기

```powershell
$engine = 'C:\Program Files\Epic Games\UE_5.8'
pwsh -NoProfile -File .\Tools\rebuild.ps1 -EngineRoot $engine
```

`$engine`은 실제 설치 경로로 바꾸세요. 스크립트가 `MMOEditor`를 빌드하고 시험장과 관련 에셋을 생성합니다. 끝나면 `Project\MMO.uproject`를 Unreal Editor에서 열고, 콘텐츠 브라우저의 `Content/Levels/RebuildSandbox` 레벨을 열어 **Play**를 누르세요. 시험장 생성 결과는 `Project\Saved\RebuildBootstrap.json`, 에디터 로그는 `Project\Saved\Logs`에 있습니다.

### Windows 실행 파일 만들기

에디터를 닫고 키트 루트에서 아래 명령을 실행하세요. 같은 PowerShell 창에서 앞 단계의 `$engine` 값을 사용합니다.

```powershell
pwsh -NoProfile -File .\Tools\rebuild.ps1 -EngineRoot $engine -Package
```

완료되면 `Output\Windows\MMO.exe`를 실행하세요. 실행 파일을 다른 곳으로 옮길 때는 `Output\Windows` 폴더 전체를 복사하세요. 검사 도구가 사용하는 실제 게임 실행 파일은 `Output\Windows\MMO\Binaries\Win64\MMO.exe`입니다.

### 패키지 기능 확인

실행한 게임을 닫은 뒤 아래 명령을 실행하면 카메라 가림, 프리셋 입력, 가드, 그래픽 설정을 검사합니다.

```powershell
pwsh -NoProfile -File .\Tools\verify.ps1
```

결과는 `Verification\execution.json`과 항목별 로그에 저장됩니다. 빌드 실패 시 터미널의 첫 오류와 Unreal Build Tool 또는 AutomationTool이 표시한 로그 경로부터 확인하세요. 시험장 생성 실패는 `Project\Saved\Logs`에서 확인할 수 있습니다.

## 4. 기능을 이어서 개발하기

- `FEATURE_MATRIX.md`에서 기능별 확인 항목을 찾으세요. 파일 무결성, 독립 빌드, 기능 실행 범위는 `Manifest.json`의 `validation`에 각각 기록됩니다. 새 PC에서 확인한 결과도 별도로 남기세요.
- 실제 배경이나 캐릭터 모델을 연결할 때는 `RESOURCE_CONTRACTS.md`의 교체 규격을 확인하세요. `Project/SourceArt/Characters/MannequinAtlas`에는 마네킹 파츠 시트와 편집용 Blender 파일이 있습니다.
- 이전 작업의 변경 이력은 `Reference/Docs/Updates/README.md`, 구현 설명은 `Specification/implementation-explanations.json`에서 찾을 수 있습니다.
