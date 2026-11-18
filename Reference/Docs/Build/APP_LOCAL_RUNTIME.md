# Windows 필수 실행 DLL 동봉

## 변경 이유

다른 머신에서 VC++ 재배포 패키지 설치가 요구되고 설치 과정이 멈췄다는 사용자 제보에 대응했다. 대상 머신의 설치 로그가 없으므로 설치 중단 원인 자체는 확정하지 않는다. 이번 변경은 설치 프로그램에 의존하지 않도록 게임 실행에 필요한 DLL을 게임 폴더에 함께 배포하는 것이다.

## 빌드 설정

- `Config/DefaultGame.ini`에서 `IncludeAppLocalPrerequisites=True`와 `ApplocalPrerequisitesDirectory=(Path="$(EngineDir)/Binaries/ThirdParty/AppLocalDependencies")`를 지정했다.
- `Scripts/build_windows_package.ps1`은 `-applocaldirectory`를 명시한다. 명령줄 UAT는 이 값이 없으면 App-local 파일을 스테이징하지 않으므로 에디터 설정 변경만으로 끝내지 않는다.
- UE 5.8이 제공하는 `Engine/Binaries/ThirdParty/AppLocalDependencies/Win64/x64` 아래의 재배포 DLL을 사용한다. 임의 DLL 다운로드나 System32의 DLL 복사는 하지 않는다.
- 현재 엔진 제공 VC 런타임은 14.50.35719.0이다. 게임의 14.44 도구 체인보다 새 버전이다.
- 실제 게임 실행 파일이 있는 `Windows/MMO/Binaries/Win64`에 CRT·UCRT·DirectX 관련 파일이 배치된다. 별도의 엔진 실행 파일이 스테이징되면 해당 실행 폴더도 UAT가 처리한다.
- 빌드 전 원본 CRT 3개와 완료 후 패키지의 CRT 3개 존재를 검사하여 누락 시 실패로 보고한다.

## 배포와 제한

`Windows` 폴더 전체를 함께 복사한 뒤 최상위 `MMO.exe`를 실행한다. 실행 파일 하나만 복사하거나 기존 패키지의 일부 DLL만 교체하지 않는다. 게임과 함께 제공되는 DLL의 업데이트는 새 패키지 배포로 반영해야 한다.

이 개발 머신에는 VC 런타임이 설치되어 있으므로 여기서 실행하는 것만으로 미설치 머신의 성공을 보장할 수 없다. 실제 프로세스가 패키지 내부의 CRT DLL을 로드하는지 확인하고, 설치가 멈췄던 머신에서 새 폴더 전체로 재시험해야 한다. Windows 운영체제·그래픽 드라이버 등 기존 실행 조건까지 제거하는 변경은 아니다.

2026-10-12 생성한 패키지에서 msvcp140.dll·vcruntime140.dll·vcruntime140_1.dll이 모두 게임 폴더에서 로드된 것을 확인했다. GPU를 사용하지 않는 실행 검사로 새 메인 맵 로드와 의뢰 복원도 통과했다. 로드 경로는 `APP_LOCAL_RUNTIME_CHECK.json`에 보관했다. 배포 폴더의 DLL 58개도 원본 패키지와 해시가 일치한다.

이미 열려 있는 에디터의 설정에는 기존 값이 남아 있을 수 있으므로 에디터에서 직접 패키징할 때는 한 번 재시작하여 새 설정을 읽는다. 제공된 빌드 스크립트는 매번 명령줄에 App-local 경로를 전달하므로 이 설정 캐시에 의존하지 않는다.

참고: [Epic 패키징 설정](https://dev.epicgames.com/documentation/unreal-engine/project-section-of-the-unreal-engine-project-settings?lang=en-US), [Microsoft VC++ 배포 방식](https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files?view=msvc-170).
