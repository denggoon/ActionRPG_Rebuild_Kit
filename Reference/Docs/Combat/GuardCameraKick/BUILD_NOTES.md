# 빌드·검증 기록

2026-10-29. Windows 전체 쿠킹을 완료했다. 새 FGuardKickStage 반영 때문에 SkipCook을 쓰지 않았다.

설치된 Fab 0.0.22가 FabToolset 모듈을 선언하지만 설치 엔진의 사전 컴파일 UE5Rules에는 해당 규칙이 없어 기본 에디터 빌드가 실패했다. 프로젝트나 엔진의 플러그인 설정은 수정하지 않았다.

- 에디터 모듈: Build.bat MMOEditor Win64 Development -Project=... -DisablePlugin=Fab
- 자료 저장 명령: UnrealEditor-Cmd ... -DisablePlugins=Fab
- 패키징: Scripts/build_windows_package.ps1 -ArchiveDirectory .../GuardCameraKickPackage -SkipEditorBuild -DisabledCookPlugins Fab

게임 타깃에는 편집기 플러그인 비활성화 인수를 주지 않았다. 설치 플러그인의 규칙 불일치 자체는 남아 있다. 엔진 파일·권한·설치 캐시를 임의 수정하지 않았다.

Verification/results.json은 30fps 실제 패키지 검사 74개, execution.json은 실행 파일 해시와 촬영 기록이다. 카메라 축 잠금 검사 42개는 Docs/CameraPresets/DragLockVerification/execution.json의 같은 실행 파일 해시로 확인한다. 배포 뒤 deployment.json과 deployed-files.json에 복사 검증을 기록한다.
