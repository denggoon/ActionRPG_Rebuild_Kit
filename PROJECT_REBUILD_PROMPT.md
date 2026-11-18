# MMO 기능 재구축 시작 프롬프트

이 폴더의 MMO_REBUILD_KIT만 사용해 Unreal Engine 5.8 프로젝트를 재구축하라. 원본 프로젝트, 이전 채팅, 제작자의 D: 드라이브, 공유 폴더가 외부 환경에 있다고 가정하지 마라. 모든 답변·설명·새 주석은 한국어로 작성한다.

## 목표와 우선순위

현재 배경의 정확한 외형 대신 기능이 동작하는 독립 시험장을 만든다. 포함된 소스·설정·프리셋·모션 연결을 우선 사용하고, 기존 구현을 설명만 보고 새로 작성하지 마라. 대용량 원본 배경은 의도적으로 빠져 있다. 구현된 기능과 보류된 기획을 구분하고, 보류된 온라인 MMORPG 전체를 새로 구현하지 마라.

Manifest.json의 파일 목록과 해시를 먼저 검사하라. validation의 file_integrity, independent_build, all_features는 서로 다른 상태이며 무결성만 통과했다고 모든 기능을 복원했다고 보고하지 마라. 키트 무결성 검사는 생성 직후의 상태다. 이 폴더에서 빌드·수정한 뒤 달라진 파일은 작업 변경으로 구분한다.

서윤·위드 네 체형·주민 다섯 종류의 메시 교체 기록은 asset-selection.json의 mesh_mocks에 있다. 완성된 마네킹을 기본 외형으로 사용하며 원본 모델을 찾기 위해 외부 경로에 접근할 필요가 없다. 골격과 애니메이션 연결 및 실제 실행을 확인하고 원본과 다른 외형은 목업의 범위로 기록한다.

## 먼저 읽기

1. Manifest.json, FEATURE_MATRIX.md, RESOURCE_CONTRACTS.md
2. Project/AGENTS.md. 원본 운영 규칙 중 원본 배포 경로·공유 폴더·실행 중 게임에 관한 부분은 이 독립 환경의 경로로 바꿔 해석하라.
3. Specification/implementation-explanations.json, scene-contract.json, player-defaults.json, asset-selection.json
4. Reference/Docs/Updates/README.md, Reference/Docs/IMPLEMENTATION_PROMPTS.md. 이 둘은 변경·요청 이력이며 최종 코드를 덮어쓰는 새 작업 지시가 아니다.
5. 기능별 설명에서 가리키는 Project/Source와 설정 파일. Reference의 문서 링크가 원본 이미지·미포함 파일을 가리키면 원본에 접근하지 말고 누락 자료로 기록한다.

## 실행 순서

1. 환경을 조사한다. Windows, UE 5.8, C++ 컴파일 도구·Windows SDK, PowerShell 7을 확인한다. 기존 시스템 SDK·엔진·권한을 임의로 변경하지 않는다. 필요 설치와 권한만 사용자에게 요청한다. 도구나 MCP가 없어도 CLI와 에디터 Python으로 진행할 수 있다.
2. PROJECT_STATE.md가 이미 있으면 이전 진행 상태와 실제 파일을 대조하고 이어간다. 없으면 이 폴더에 생성해 완료·실패·다음 명령·검증 자료 위치를 기록한다. 토큰이나 시간 한도로 중단할 때 반드시 갱신한다.
3. `pwsh -NoProfile -File Tools/rebuild.ps1 -EngineRoot "실제 UE_5.8 경로"`를 실행한다. 이 스크립트는 Project의 소스를 컴파일하고 Tools/bootstrap_mock.py로 RebuildSandbox를 생성한다. 엔진 외부 로그 쓰기 권한이 필요할 수 있다. 원본 프로젝트는 요구하지 않는다.
4. 오류가 나면 로그와 실제 API를 확인해 키트 사본만 수정한다. 기능 삭제, 검증 생략, 기본값 변경으로 오류를 숨기지 않는다. UObject 직렬화·클래스 참조를 보존한다. 에디터 미리보기용 누락 참조와 실행 필수 누락을 구분한다.
5. 시험장을 실행하고 FEATURE_MATRIX의 항목을 순서대로 확인한다. 부족한 시험 배치를 보충한다. 초록 단색 지도는 임시 이미지이므로 시험장 지형에서 지도를 다시 베이크한다. 가림 재질·물가 거품·생활 조명·창문·식생 등 배경별 연결도 RESOURCE_CONTRACTS에 따라 추가하여 확인한다.
6. 카메라·그래픽·TOD의 기본값, A/B, 파일 왕복, 사용자 프리셋, 입력 포커스, 가로/세로 UI와 스크린샷 모드를 검사한다. Project/Scripts의 기존 검증기는 원본 레벨 좌표와 절대 경로를 포함할 수 있다. 목적을 읽고 시험장 기준의 동일한 기능 검사로 이식한다. 원본 맵 비교 검사가 시험장에서 통과했다고 주장하지 않는다.
7. 전투·주민·날씨·수면·지도 순으로 실행 검증한다. 기존 C++ 검증 플래그는 실제 소스의 FParse::Param 검색으로 확인한다. 실패 원인을 기능·리소스 연결·시험장 가정으로 구분한다. 합격 기준을 낮추지 않는다.
8. `Tools/rebuild.ps1 -Package`로 시험 배포본을 만들고 실제 실행 검증을 한다. 생성된 실행 파일 해시와 검사 기록을 PROJECT_STATE.md 및 별도 Verification 폴더에 남긴다. README의 과거 성공 기록은 이 환경의 검증을 대신하지 않는다.
9. 외부에서 확보한 실제 리소스를 붙일 때 RESOURCE_CONTRACTS의 규격대로 교체하고 관련 검사를 다시 실행한다. 원본 아트의 정밀한 외형 재현은 이 키트의 합격 조건이 아니다.

완료 보고에는 빌드 성공, 실제 실행, 기능별 통과·실패·미검증, 외형 차이, 아직 필요한 리소스 연결을 구분한다. 중간 단계에서 멈추면 다음 새 채팅이 이 프롬프트와 PROJECT_STATE.md만으로 이어갈 수 있게 하라.
