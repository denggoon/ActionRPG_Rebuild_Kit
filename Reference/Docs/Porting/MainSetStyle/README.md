# MainSet 언리얼 포팅 기록

## 구성

- 원본: `D:\Portfolio\UnrealProjects\gg\Content\Main_set.umap` (Unreal 5.7)
- MMO로 복사한 원본 패키지: `/Game/Main_set`
- 실제 게임용 작업 맵: `/Game/Levels/MainSet_MMO` (Unreal 5.8)
- 의존 패키지: 327개, 약 615MB. `StylizedProvencal`과 `MeshyImports` 중 실제 참조된 에셋만 같은 `/Game` 경로로 복사했다.
- `gg` 프로젝트와 복사한 `/Game/Main_set`은 변경하지 않았다. 작업 맵에서만 체크무늬 시험 구역의 PlayerStart를 제외하고 들판의 PlayerStart 하나를 유지했다.

## 그래픽 모드

T키 순환은 `원본 → 젤다풍 → 마비노기 모바일풍 → 트리 오브 세이비어풍 → 원본`이다. 현재 모드는 HUD의 왼쪽 미니맵 위 라벨에 표시된다.

동료 레벨의 랜드스케이프, 풀, 건물, 나무와 텍스처를 보존했다. 새 룩은 레벨에 이미 사용된 `MI_PP_ToonShading`의 스타일별 인스턴스, 랜드스케이프의 `L1/L2 Albedo Tint` 동적 매개변수, 카메라 색 보정으로 구현했다. Unity에서 임시로 만든 초원 텍스처와 장식 나무는 가져오지 않았다. 그러므로 두 엔진의 셰이더 파일이나 픽셀 결과가 동일한 것은 아니다.

스타일 재질은 `/Game/Ported/MainSet/StylizedLook/MI_MainSet_*_Toon`에 있으며, `Scripts/setup_main_set_port.py`가 작업 맵과 함께 준비한다. C++ 전환 코드는 `Source/MMO/TestLevelCharacter.cpp`의 `CacheMainSetLook`과 `ApplyMainSetLook`에 있다. 기존 TestLevel의 재질 전환 경로는 유지했다.

`MainSet_MMO`는 기존 `BP_TestLevelGameMode`를 사용해 Seoyoon 메시·애니메이션·HUD를 그대로 가져온다. 시작 카메라만 이 맵에서 270도 방향과 30도 고도로 설정했다. 이동, 줌, 우클릭 카메라 조작은 기존 코드와 같다. 프로젝트의 게임 기본 맵과 에디터 시작 맵 모두 `MainSet_MMO`로 변경했다.

## 검증

- Unreal 5.8에서 작업 맵 로드, 1,481 액터 및 모든 참조 에셋 확인
- Seoyoon GameMode, 단일 들판 PlayerStart, 랜드스케이프 동적 재질 143개 확인
- Editor와 Win64 Development 게임 타깃 빌드 성공
- 실제 렌더러에서 네 모드 스크린샷 저장, 게임 실행 중 4단계 전환·원복 검사 통과
- 비교 이미지: 이 폴더의 `Original.png`, `Zelda.png`, `MabinogiMobile.png`, `TreeOfSavior.png`

이 캡처는 기본 시작점의 한 구도이다. 마을·숲·밤 장면에서의 최종 색감은 아직 별도로 검증하지 않았다. 맵의 식생과 모델은 동료 에셋 그대로이므로 Unity의 스타일 장식과 일대일로 대응하지 않는다.

## Windows 패키지 검증 (2026-10-01)

세 스타일 재질 인스턴스는 C++의 런타임 경로 문자열로만 로드되어 최초 패키지에서 쿠킹되지 않았다. `Config/DefaultGame.ini`의 `DirectoriesToAlwaysCook`에 `/Game/Ported/MainSet/StylizedLook`을 추가했다. 별도 검증 패키지 `Saved/StylePackageVerify/Windows`를 생성해 실행한 결과, 누락 재질 경고 없이 네 단계 전환·원복(`MAIN_SET_STYLE_CYCLE_OK`)이 통과했다. 실제 렌더러의 네 스타일 캡처는 해당 패키지의 `MMO/Saved/Screenshots/MainSet_Style_0.png`부터 `MainSet_Style_3.png`까지 있다.

검증 패키지는 기존 `D:/Portfolio/UnrealProjects/Build/MMO_Unreal`을 덮어쓰지 않았다. 쿠킹에는 `Meshy` 플러그인 재질 참조 누락과 기존 `M_TestLevelCelPostProcess` 셰이더 오류 경고가 남아 있으므로, 배경 에셋 품질은 별도로 점검해야 한다.

## 성능 조사 (2026-10-01)

Windows Development 검증 패키지를 실제 게임 실행 파일 하나만 띄워 CSV로 측정했다. 첫 80프레임을 제외한 220프레임의 프레임 시간 중앙값은 13.66ms(약 73fps), 95백분위는 16.53ms(약 60fps)였다. 게임 스레드 중앙값은 3.95ms, 렌더 스레드 13.70ms, GPU 11.87ms였다. 다만 오프스크린 측정은 명령행의 해상도 설정을 따르지 않고 로그상 888×500으로 렌더링되므로, 이 수치를 1280×720 성능으로 해석하면 안 된다. 실제 실행 해상도에 따른 추가 비교가 필요하다.

앞서 기록했던 약 10fps와 GPU 패스별 18.8/17.7/12.5/10.7ms는 테스트 실행 파일을 중복 실행한 상태에서 나온 오염된 수치여서 무효다. 다만 `Seoyoon_RunLoop` LOD0의 정점 수 1,091,107개는 에셋 검사로 확인한 사실이다.

원본 `Seoyoon_RunLoop`에는 LOD0 하나뿐이었다. 원본을 수정하지 않고 `Seoyoon_RunLoop_Performance` 사본을 만들어 LOD1(346,132 삼각형), LOD2(173,066 삼각형)를 생성·저장했다. 이 사본은 아직 `BP_Seoyoon`에 연결하지 않았으므로 현재 실행/패키지 성능은 변하지 않는다. 처음의 LOD4까지 일괄 생성 시 페이징 파일/가상 메모리 부족이 발생해 중단했고, 이후 단계별 생성은 성공했다. 원본 에셋과 BP는 변경되지 않았다.

TSR을 TAA로 바꾸거나 Lumen 하드웨어 레이 트레이싱을 런타임에 끄는 이전 임시 비교도 중복 실행의 영향을 받았으므로 폐기했다. 이 옵션은 프로젝트 기본값에 반영하지 않았다.

## 보수적 성능 조정 (2026-10-02)

원격 화면 녹화에서는 창 모드의 원본 약 60~70fps, 이동하며 숲·풀을 보는 구도에서 스타일에 따라 약 38~48fps가 표시됐다. 원격 전송의 체감 지연과 게임 자체의 프레임 저하는 별개다. 패키지 CSV에서도 게임 스레드는 대체로 4~5ms이고 GPU/렌더 스레드 시간이 구도와 해상도에 따라 늘어나는 점을 확인했다. 실행 조건이 조금만 달라도 측정값이 크게 흔들려 단일 실행의 수치만으로 스타일 후처리 자체를 주범으로 단정하지 않는다.

`Config/DefaultScalability.ini`에서 Epic 안티앨리어싱의 TSR 이력 해상도만 200%에서 150%로 낮췄다. 실제 출력 해상도, 내부 렌더 해상도, 풀 밀도, 그림자 기능은 그대로다. 새 검증 패키지는 `Saved/StylePerfVerify/Windows`에 만들었고, 로그에서 `r.TSR.History.ScreenPercentage:150` 및 `MAIN_SET_STYLE_CYCLE_OK`를 확인했다. 기존 `Saved/StylePackageVerify/Windows`와 `D:/Portfolio/UnrealProjects/Build/MMO_Unreal`은 덮어쓰지 않았다.

같은 QHD·시작 위치·식생 방향(orbit 0도)에서 첫 70프레임을 제외하고 구형/신형 패키지를 재측정한 한 쌍의 중앙 프레임 시간은 18.44ms/18.00ms, GPU 시간은 16.29ms/16.06ms였다. 다른 쌍은 19.81ms/17.91ms였으므로 이 변경은 소폭 개선으로 해석해야 하며 35fps 장면의 완전한 해결책은 아니다. 풀 표시 거리를 25% 줄인 런타임 시험은 성능 이득이 재현되지 않아 채택하지 않았다. 레이 트레이싱과 그림자 품질 저하도 채택하지 않았다.

작업 맵에는 배치형 식생 5,047 인스턴스가 있고, Landscape Grass는 최대 7,500cm까지 생성된다. 주요 풀 메시에는 LOD 4단계가 이미 있으며 풀의 동적 그림자는 대부분 꺼져 있다. 반면 `SM_Tree_02`와 `SM_Tree_03`은 Nanite가 꺼져 있고 LOD가 1단계뿐이어서 원거리 나무 LOD 후보로 선정했다.

MMO 프로젝트의 두 나무 메시를 수정하기 전에 원본 복사본을 `/Game/Ported/MainSet/PerformanceBackups/SM_Tree_02_PreLOD`, `SM_Tree_03_PreLOD`로 보관했다. `gg` 프로젝트는 수정하지 않았다. MMO 메시 각각에 원본 LOD0을 유지하고 원거리용 LOD1(삼각형 50%, 화면 크기 0.25), LOD2(삼각형 25%, 화면 크기 0.08)를 추가했다. 변경 스크립트는 `Scripts/add_mainset_tree_lods.py`이며, 전체 에디터에서 한 번 실행하는 용도다.

나무 LOD를 포함한 새 패키지는 `Saved/StylePerfLODVerify/Windows`에 있다. 실제 렌더러에서 네 스타일의 순차 캡처가 완료됐다. 시작점의 특정 180도 구도는 벽에 가려져 화질 비교에 적합하지 않으므로, 나무 LOD의 팝핑 여부는 플레이 중 숲 구도에서 추가 확인해야 한다. QHD 오프스크린 같은 시작점·구도에서 TSR만 적용한 패키지 대비 프레임 시간 중앙값은 구도별로 7.63→7.44ms, 7.98→7.51ms였다. 실행 환경의 변동과 나무가 적게 보이는 시작점 때문에 이 수치만으로 식생 밀집 장면의 개선 폭을 확정할 수 없다. 특히 드로콜 수와 화면 전체 삼각형 수는 거의 변하지 않았다. 따라서 큰 프레임 향상을 주장하지 않으며, 실제 35fps가 나오던 숲 구도에서 재측정해야 한다.

## 돌광장 충돌 수정 (2026-10-02)

`Round_Cobblestone_Plaza_Import0003`의 단순 충돌과 Pawn 차단은 정상이며, 광장 표면은 약 Z=116cm에서 검출됐다. 진입을 막은 것은 광장을 넓게 덮는 장식용 `Rocky-Mountain-8K-Texture_Import0005` 액터의 충돌이었다. 이 산은 76배 확대되어 광장 위의 수직 추적 시작점(Z=1000cm)까지 충돌이 닿았다. 따라서 광장의 턱 높이 또는 점프 높이가 핵심 원인이 아니다.

작업 맵의 산 액터 `StaticMeshActor_12`만 `Custom` 충돌 프로필로 바꾸어 Pawn 채널을 Ignore로 설정했다. 나머지 채널은 Block을 유지하고 산의 메시·재질·위치는 변경하지 않았다. 광장 메시와 아래 랜드스케이프의 충돌도 유지했다. 수정 전 맵은 `Saved/CollisionBackups/MainSet_MMO_PreMountainPawnIgnore_20261002.umap`에 보관했다. 동료의 `gg` 프로젝트와 원본 산 메시 에셋은 변경하지 않았다. 재현용 스크립트는 `Scripts/fix_mainset_plaza_backdrop_collision.py`이며 변경 전 Block 상태를 전제로 하므로 이미 수정된 맵에는 재실행하지 않는다.

수정 후 전체 에디터에서 맵을 다시 로드해 `Custom / Pawn: Ignore`가 저장됐음을 확인했다. 별도 Windows 패키지 `Saved/PlazaCollisionVerify/Windows` 빌드가 성공했고, 실행 시 `MainSet_MMO` 로드 및 `MAIN_SET_STYLE_CYCLE_OK`를 확인했다. 실제 플레이어가 광장 가장자리로 이동해 표면에 착지하는 동작은 아직 수동 플레이로 재검증해야 한다. 기존 `Saved/StylePerfLODVerify/Windows`와 외부 배포본은 덮어쓰지 않았다.

## 트리 오브 세이비어 식생 표현 개선 (2026-10-02)

참고 이미지에서 중요한 것은 장식의 개수보다 지면과 식생의 붓질 같은 질감, 무광 표면, 따뜻한 빛과 차가운 그늘의 분리다. 시작 들판에 꽃·나무를 추가하는 초기 시안은 이 차이를 해결하지 못해 제거했다. 맵의 액터와 식생 인스턴스 수는 바꾸지 않았다.

`MI_MainSet_TreeOfSavior_Toon`의 강한 음영 압축을 완화해 원래 알베도 질감을 더 남기고, 카메라 색 보정에서 밝은 면은 따뜻하게, 그늘은 청록빛으로 분리했다. 랜드스케이프 풀은 노란색 단색에 가까워지지 않도록 세이지색으로 조정했다. 기존 풀·잎 재질 14개의 트오세 전용 복사본은 `/Game/Ported/MainSet/StylizedLook/Foliage`에 있다. 이 복사본에서 법선광·반사광·발광을 줄여 무광 표면으로 만들고, 잎은 푸른 세이지색, 풀은 따뜻한 올리브색으로 나누었다. 들판 잔디의 불투명도를 낮춰 아래의 지면 텍스처가 드러나도록 했다. 생성 스크립트는 `Scripts/create_tos_foliage_variants.py`, 후처리 갱신 스크립트는 `Scripts/refine_tree_of_savior_material.py`다.

T키로 트오세 모드에 들어가면 해당 식생 컴포넌트의 재질을 전환하고, 다른 모드에서는 원본 재질로 복원한다. 스트리밍으로 늦게 생기는 식생은 트오세 모드 동안 5초 간격으로 보강한다. 스타일 에셋 디렉터리는 이미 Windows 쿠킹 대상에 포함되어 있다. `MainSet_MMO`의 이 구도에서는 지면과 식생 표현이 개선되지만, 참고 이미지의 손으로 그린 배경·건물·아이소메트릭 구도까지 동일하게 구현한 것은 아니다. 기존 배경 모델의 형상과 원본 텍스처는 그대로다.

`MMOEditor` 및 Windows Development 게임 타깃 빌드가 성공했다. 별도 패키지 `Saved/ToSStyleVerify/Windows`를 쿠킹·실행하여 `MAIN_SET_STYLE_CYCLE_OK`와 식생 재질 910개 연결을 확인했다. 패키지의 실제 렌더러 캡처로 이 폴더의 `TreeOfSavior.png`를 갱신했다. 기존 외부 배포본은 갱신하지 않았다. 쿠킹 로그에는 이전부터 있던 `M_TestLevelCelPostProcess` 셰이더 오류와 일부 원본 블루프린트 경고가 남아 있으며, 이번 MainSet 식생 재질은 정상 로드됐다.

## 트오세 전용 수채화 지면 원화 추가 (2026-10-02)

기존 지면 텍스처의 사진 질감은 색 보정과 식생 재질 조정만으로 동화풍 붓질로 바꿀 수 없었다. 새로운 초원·흙길 알베도 원화 두 장을 `SourceArt/TreeOfSavior/MeadowWatercolor.png`와 `EarthWatercolor.png`에 저장하고, `Scripts/import_tos_ground_textures.py`로 `/Game/Ported/MainSet/StylizedLook/Textures`에 가져왔다. 원화는 특정 게임의 기존 화면이나 텍스처를 복제하지 않은 새 리소스다.

트오세 모드에서는 랜드스케이프의 `L2 Albedo`와 `L1 Albedo` 동적 텍스처 매개변수를 새 원화로 전환한다. 다른 모드에서는 기존 `T_Grass_B`와 `T_Dirt_B`로 복원한다. 레벨의 조경·충돌·원본 에셋은 바꾸지 않았다. 최종 비교 캡처는 `TreeOfSavior_Watercolor.png`다. 이 변경을 포함한 별도 Windows Development 패키지는 `Saved/ToSWatercolorVerify/Windows`에 있다. 실제 실행에서 네 단계 전환·원복(`MAIN_SET_STYLE_CYCLE_OK`), 식생 재질 910개 연결, 새 지면 텍스처 렌더를 확인했다. 기존 외부 배포본은 갱신하지 않았다.
