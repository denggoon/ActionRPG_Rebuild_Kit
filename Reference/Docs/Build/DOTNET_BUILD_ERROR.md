# 빌드 도구의 dotnet 오류 조사

2026-10-08 사용자 제보: dotnet.exe 응용 프로그램 오류, 예외 코드 `0xe0434352`.

## 재현한 원인

제한된 Codex 파일 시스템에서 엔진 제공 .NET 10.0.203으로 UnrealBuildTool을 실행하면 다음 예외를 재현했다.

```text
Unhandled exception. System.UnauthorizedAccessException: Access to the path is denied.
  at System.IO.FileSystem.MoveFile(...)
  at EpicGames.Core.FileReference.Move(...)
  at EpicGames.Core.Log.BackupLogFile(...)
  at UnrealBuildTool.UnrealBuildTool.Main(...)
```

UE 5.8 `UnrealBuildTool.cs`는 명령줄 옵션을 처리하기 전에 `%LOCALAPPDATA%/UnrealBuildTool/Trace.uba`를 백업한다. 이 파일 이동이 거부되면 초기화 중 처리되지 않은 .NET 예외로 종료된다. `-Log=프로젝트/Saved/...`를 지정해도 이 초기 백업 경로는 변경되지 않아 같은 오류를 재현했다.

파일 접근을 허용하는 실행 권한으로 같은 엔진의 Build.bat과 RunUAT.bat을 실행하면 에디터 빌드·게임 빌드·패키징은 정상 완료됐다. 따라서 이번 작업 중 확인한 오류는 게임의 C++ 실행 오류나 SDK 부재가 아니라 빌드 프로세스의 파일 접근 권한 문제다.

사용자의 이미지에는 실패 프로세스 경로·예외 메시지가 없고 Windows 이벤트 기록에도 해당 제보의 예외가 남아 있지 않았다. 이미지 속 모든 발생을 같은 원인으로 단정할 수는 없지만, 작업 중 발생 가능한 동일 유형의 .NET 실패를 재현하고 원인을 확인했다. 장시간 실행 중인 Rider Roslyn Worker도 확인했으나 해당 프로세스를 이 오류의 원인으로 볼 증거는 없어서 종료하거나 IDE 설정을 바꾸지 않았다.

## 적용한 예방

- Codex에서 엔진 빌드 도구를 호출할 때 필요한 외부 로그 폴더 접근을 허용하는 실행 권한을 사용하도록 프로젝트 작업 지침에 기록했다.
- `Scripts/build_windows_package.ps1`은 빌드 전에 로그 폴더 쓰기·이동을 검사한다. 실패하면 .NET을 실행하지 않고 한국어 오류를 출력한다.
- 엔진·SDK 파일이나 폴더 ACL을 변경하지 않았다. 자체 SDK를 선택하는 엔진 진입점을 유지한다.

재발 시 빌드 도구 외 다른 dotnet 프로세스인지 먼저 구별하고 실제 예외 로그를 확인해야 한다. .NET 예외 코드만으로 런타임 설치·IDE·게임 코드를 임의로 변경하지 않는다.
