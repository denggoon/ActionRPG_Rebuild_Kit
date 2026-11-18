# 2026-10-07 GPU 종료 조사

13:28에 `DXGI_ERROR_DEVICE_HUNG`과 GPU 읽기 Page Fault(`AddressTranslationError`)가 발생했다. Aftermath가 식별한 활성 셰이더는 `LumenRadiosityHardwareRayTracingCS`다. 당시 로컬 GPU 메모리는 15,293MB 예산 중 3,866MB 사용으로, 메모리 사용량이 한계에 도달한 상황은 아니었다. 본 기록은 크래시 로그에서 직접 확인한 사실이다.

직전 작업은 메시 재임포트·LOD 생성 이후 PIE 반복과 종료였다. 새 WPO 코드를 직접 고장 원인으로 단정할 근거는 없으며, 엔진의 자원 수명·하드웨어 레이트레이싱 상태 또는 드라이버 문제 중 근본 원인은 덤프만으로 확정하지 못했다. 크래시 로그는 `GPUCrash-20261007-1328.log`, 원본 덤프는 `Saved/Logs/D3D12.2026.10.07-13.28.20.nv-gpudmp`에 보관한다.

`Config/DefaultEngine.ini`에서 `r.LumenScene.Radiosity.HardwareRayTracing=0`으로 해당 단계만 우회한다. 엔진 5.8 소스 `Renderer/Private/Lumen/LumenRadiosity.cpp`의 선택 분기를 확인했다. DX12·Lumen·다른 레이트레이싱 지원은 유지한다. 이 변경은 드라이버나 엔진 내부 결함을 고친 것이 아니라 실패한 계산 경로를 피하는 안정성 조치다. 소프트웨어 추적에 따라 간접 조명의 결과·비용에는 차이가 있을 수 있다.

재임포트 뒤 에디터를 재시작해 플레이 검증과 분리한다. CPU 스키닝 정점 검사는 엔진 내부에서 렌더 상태를 재생성하므로 캡처 검사와 별도로 수행한다. Windows 레지스트리의 TDR 제한이나 시스템 드라이버 설정은 수정하지 않는다.

우회 설정을 적용한 재실행에서 표면 수치 검사, 세 LOD 근접 캡처, 네 스타일 순환, 이동·더블 점프·콤보·공중 공격·복원 검사의 네 차례 PIE 종료를 완료했다. 동일 GPU 오류는 재현되지 않았다. 이 반복 결과가 모든 하드웨어·장시간 플레이의 무오류를 보장하지는 않는다.

이후 Windows Development 패키지의 실제 D3D12 실행에서도 설정 값 0, 이동 검증 PASS, 정상 종료를 확인했다. 에디터는 빌드 전 정상 종료했다. 기록은 `Saved/Logs/PoseSurfacePackageRun.log`다.

Epic의 [GPU 크래시 조사 문서](https://dev.epicgames.com/documentation/unreal-engine/dealing-with-a-gpu-crash-when-using-unreal-engine)는 GPU 덤프·breadcrumb으로 실패 경로를 조사하는 절차를 설명한다. 이 프로젝트의 판단 근거는 위 로컬 덤프다.
