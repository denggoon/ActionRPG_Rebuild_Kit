# Main_set31 배경 편입

2026-10-29 동료에게 받은 UE 5.7 프로젝트의 `/Game/Main_set31`을 MMO의 UE 5.8 작업 사본에서 변환했다. 플레이용 레벨은 `/Game/Levels/MainSet31_MMO`다. 원본 기획의 새로운 콘텐츠를 추가한 작업이 아니라, 사용자가 지정한 배경을 교체하고 기존 구현을 연결하는 작업이다.

## 파일과 참조의 분리

원본 gg의 종속 패키지 778개를 조사했다. 기존 MMO 파일과 SHA-256이 같은 228개는 재사용하고, 다른 550개와 그 파일을 참조하는 상위 에셋은 `/Game/Backgrounds/MainSet31`로 분리했다. `Saved/MainSet31Migration`의 독립 작업 사본에서 에셋 이름 변경 API로 경로와 참조를 함께 저장한 뒤, 새 경로의 파일만 MMO에 복사했다. 원본과 기존 공용 에셋을 같은 이름으로 덮어쓰지 않는다.

gg를 읽을 때는 설치된 UE 5.7의 Meshy·Tripo 플러그인을 사용했다. 작업 사본에는 필요한 Meshy 재질 콘텐츠만 옮겼고, 게임 배경의 저장 참조에는 해당 플러그인 모듈 의존성이 없다. MMO의 플러그인 목록에 Tripo를 추가하지 않았다. 새 모델을 Tripo에서 직접 가져오는 기능을 사용하려면 별도로 해당 엔진용 플러그인이 필요하다.

## 게임 기능 연결

- 기존 게임 모드와 플레이어 시작 위치를 유지한다. gg에 남은 플레이어 임포트 견본과 NPC의 정적 원본은 게임에서 제외한다.
- 주민 12명의 현재 메시·재질·애니메이션·인사 몽타주를 유지한다. 원본 NPC와 의자의 새 위치를 기준으로 기존 보정 오프셋을 옮긴다. 어린이의 앉기와 옷·머리 보정도 현재 에셋을 계속 사용한다.
- 훈련 허수아비 3개를 이전 위치에서 새 바닥에 맞춰 배치한다. 전투·가드·킥·피해·의뢰·HUD·Enhanced Input은 기존 모듈을 사용한다.
- 현재 TOD 프로필을 복제해 `DA_MainSet31_MMO_TOD`를 만들고 새 맵의 태양·하늘·안개·후처리에 연결한다. 등불·화로 발광 8개, 광원 9개, 주택 창문 1개 건물의 기존 재질과 점등 규칙을 다시 연결한다.
- 새 수면 메시에서 삼각형을 추출해 `DA_MainSet31_MMO` 물 반응 자료를 생성한다. 기존 물튀김·깊이별 감속·날씨 패널은 맵 이름으로 이 자료를 선택한다.
- 실제 새 지형을 위에서 캡처해 `T_MainSet31_MMO`와 지도 좌표 자료를 만든다. 원형 미니맵·북쪽 고정/방향 회전·월드맵·목적지·NPC 표시는 기존 UI를 사용한다.
- 새 맵과 이전 맵의 나무 잎 영역을 다시 추출해 공통 실루엣 자료에 합친다. 원본 배경 액터의 위치·크기 1,807개를 비교했다.

## 기술적 보완

지형색 복원은 이전 맵의 고정된 흙·잔디 텍스처 경로가 아니라 현재 Landscape 재질의 매개변수에서 원본을 읽는다. 지도 텍스처는 렌더 타깃의 픽셀을 읽어 sRGB 메타데이터를 먼저 설정한 뒤 한 번 압축한다. UE 5.8에서 비동기 압축 도중 소스 감마가 달라지는 오류를 피한다.

새 배경의 레이트레이싱 상주 지오메트리는 약 188MB로 관측됐다. 기존 768MB 풀의 20% 경고 기준을 넘어서므로 풀 예산을 1,024MB로 조정했다. 이는 메모리의 상한에 여유를 주는 설정이며, 프레임 속도를 보장하는 최적화나 모든 지오메트리를 즉시 할당하는 설정은 아니다. 세부 원리는 [Epic 레이트레이싱 성능 문서](https://dev.epicgames.com/documentation/unreal-engine/ray-tracing-performance-guide-in-unreal-engine)를 참고한다.

## 코드와 검증 자료를 읽는 순서

1. `source.json`·`current.json`: 원본과 이전 MMO의 연결 조사
2. `Scripts/prepare_main_set31_migration.py`·`migration-plan.json`: 파일 비교와 경로 분리
3. `Scripts/migrate_main_set31_assets.py`·`validate_main_set31_migration.py`: 엔진의 참조 재작성과 재실행 확인
4. `Scripts/install_background_migration_31.py`·`integrate_main_set31.py`: 파일 편입과 게임 기능 배치
5. `Scripts/finalize_main_set31_assets.py`·`merge_main_set31_tree_profiles.py`: 환경·지도·충돌·나무 데이터
6. `Scripts/audit_main_set31_files.py`·`file-preservation.json`: 전달 원본 778개와 이전 MMO 맵의 보존 검사
7. `Scripts/verify_background_package_31.ps1`·`verify_main_set31_systems.ps1`: 실제 패키지의 전투·환경·지도·UI 검사

원본 맵의 디스크 파일 `MainSet14_MMO.umap`은 보존한다. 이전 시작 설정은 `Saved/MainSet31Backup`에 있다. 이전 맵을 복구하려면 기본 게임·에디터 맵과 쿠킹 대상 맵을 함께 되돌린다. 이번 패키지의 시작 맵만 이전 맵으로 바꾸면, 쿠킹하지 않은 레벨을 열려고 할 수 있으므로 재패키징이 필요하다.

새 레벨을 다시 받을 때도 의존성·충돌·NPC 기준점·환경 바인딩·수면 자료·지도 이미지와 패키지 검사를 다시 수행해야 한다. 파일 이름만 교체하는 방식으로 기능 보존을 보장할 수는 없다.
