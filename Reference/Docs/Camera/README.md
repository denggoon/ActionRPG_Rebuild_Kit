# 이동 시 패키지 카메라 떨림 수정

캐릭터의 Actor Tick에서 카메라를 먼저 갱신한 뒤 CharacterMovement가 이동을 처리했다. 카메라는 월드 위치를 절대 좌표로 유지하므로 같은 프레임에 표시되는 캐릭터와 카메라의 추적 기준이 달랐다. 이동 속도와 프레임 시간에 비례해 캐릭터가 화면에서 밀리고, 프레임 시간이 변하면 그 차이도 달라졌다.

카메라 갱신을 Actor Tick에서 제거하고 `CalcCamera`에서 실행한다. 입력·줌·선회는 기존 Tick에서 처리하며, 카메라 조회 시 이동·물리 처리가 끝난 실제 캐릭터 위치로 구도를 계산한다. 기존 FOV 환산, 공전, 얼굴 줌과 점프 높이 추적 규칙은 유지한다.

언리얼은 PostPhysics 이후 카메라를 갱신한다. 로컬 UE5.8 소스 `LevelTick.cpp`의 카메라 갱신 위치와 실제 플레이로 순서를 확인했다. [Epic의 Actor Tick 설명](https://dev.epicgames.com/documentation/en-us/unreal-engine/actor-ticking-in-unreal-engine)

## 수정 전후 측정

동일한 TestLevel에서 카메라 구도를 고정하고 이동하며, PlayerCameraManager의 실제 위치와 캐릭터 위치 사이 수평 상대 위치를 정지 시 기준과 비교했다. 프레임률 값은 제한값이며 모든 프레임이 그 속도로 렌더링됐다는 뜻은 아니다.

| 프레임률 제한 | 수정 전 최대 위치 차이 | 수정 후 최대 위치 차이 |
| --- | ---: | ---: |
| 30fps | 약 18cm | 부동소수점 오차 범위 |
| 60fps | 약 9cm | 부동소수점 오차 범위 |
| 120fps | 약 5.15cm | 부동소수점 오차 범위 |
| 30/90fps 교대 | 약 18cm | 부동소수점 오차 범위 |

측정 스크립트는 `Scripts/verify_camera_tracking.py`, 결과는 `tracking-before.json`과 `tracking-after.json`이다. 이 검사는 카메라의 한 프레임 추적 차이를 확인하며, 게임 전체 FPS나 모든 헤어·로브 물리의 안정성을 대신 측정하지 않는다.

## Windows 패키지 검증

Development 패키지에 `-VerifyCameraTracking`을 명시하면 네 프레임률 조건으로 자동 이동하고 이전 프레임 카메라 추적 기준과 캐릭터의 최종 위치 차이를 기록한 후 종료한다. 일반 실행에서는 동작하지 않으며 Shipping 코드에는 포함하지 않는다. 각 구간에 충분한 이동 표본이 있고 최대 수평 차이가 0.1cm 미만인지 검사한다.

새 패키지는 최신 기존 쿠킹 데이터와 수정된 Editor/Game 코드를 사용해 별도 생성했다. 이번 변경은 런타임 카메라 코드이며 모델·재질·ABP 에셋을 바꾸지 않아 쿠킹 데이터를 재사용했다. 실제 D3D12 렌더러와 MainSet 맵을 1920×1080에서 실행한 결과 네 구간에 30/61/121/66개의 이동 표본을 기록했고 최대 수평 추적 차이는 모두 0.000000cm였다. 로그의 `CAMERA_PACKAGE_TRACKING_CHECK PASS`로 확인했다.

패키지 빌드와 실행 결과는 `Saved/Logs/CameraTrackingPackageBuild.log`와 `CameraTrackingPackageRun.log`에 기록한다. 오프스크린 자동 이동 검증이므로 사용자가 촬영한 영상과 동일한 수동 입력 영상 비교를 완료했다는 뜻은 아니다.

## 입력 회귀 검증과 배포

수정 후 기존 입력 검사에서 우클릭 드래그의 고도 방향, T키 그래픽 스타일 순환, UI 팝업을 연 뒤의 T키 처리가 모두 통과했다. 결과는 `Docs/Porting/TestLevel-input-verification.json`에 기록했다.

검증한 Windows 패키지를 `D:/Portfolio/UnrealProjects/Build/MMO_Unreal/Windows`에 반영했다. 부트스트랩·게임 실행 파일과 게임 패키지 데이터의 SHA-256이 검증용 패키지와 일치함을 확인했다. 기존 실행 파일과 업데이트 노트는 `Saved/Backups/CameraTracking_20261007`에 보관했고, 배포 폴더의 기존 사용자 저장 파일은 유지했다. 프로젝트와 배포 폴더의 업데이트 노트도 동일하게 갱신했다.
