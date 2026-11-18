# 기획 기반 구현 후보

검토일: 2026-10-26.

사용자가 요청한 향후 기능 목록이다. 우선순위와 첫 구현 범위는 현재 프로젝트에 맞춘 제안이며 구현 착수 승인이나 원문 확정 사양이 아니다. 원문의 수치·확률·정원·운영 일정은 [확인 사항](OPEN_QUESTIONS.md)을 거쳐 채택한다.

## 근거 위치 표기

- 각 후보의 근거 칸에 원본 문서명, 절·항목명, 문단·표 번호 또는 추출본 줄 범위를 표시했다. 링크는 검색 가능한 추출본의 해당 시작 줄을 연다.
- Word 문서의 문단·표 번호는 추출 과정에서 부여한 번호이며 Word 화면의 페이지 번호가 아니다. HTML 문서는 항목명과 추출본 줄 번호로 찾는다. 줄 범위 역시 원본 HTML의 코드 줄 번호가 아니다.
- 원본 사본은 [문서 색인](DOCUMENT_INDEX.md)에서 열 수 있다. 원문에 없는 첫 구현 규모·개발 순서·기술 구조는 제안 칸에 구분했다.

## 현재 출발점

- 구현 문서와 C++에서 확인: 지상 콤보·공중 공격, 타격·체력, 측후면 피해, 구르기·주목 퀵스텝, 허수아비 훈련, 단일 훈련 의뢰와 로컬 저장, 주민 대기·인사, 낮밤 시계·환경 연출.
- 훈련 의뢰의 목표 유형은 콤보·후방 공격·퀵스텝이며 경험치·아이템·재화 보상이 없다. 주민 인사 기능과 대화·상점·의뢰 기능은 구별한다.
- 아래 신규 후보는 확인한 코드와 구현 문서에서 완성된 플레이 흐름을 찾지 못한 항목이다. 모든 Blueprint와 레벨의 실행 상태를 검사한 결과는 아니므로 착수 전에 실제 에셋도 확인한다.
- 사용자 메모의 스크린샷 모드는 구현 완료 기록이 있다. F10 UI 숨김, F7 촬영, Esc 복귀를 제공하므로 미착수 후보에서 제외한다. [메모](../DEVELOPMENT_MEMO.md), [사용법](../ScreenshotMode/README.md).

## 먼저 연결할 기능

| 후보 | 원문에 있는 사양·항목 | 현재 구현과 연결 | 제안하는 첫 범위 |
|---|---|---|---|
| 적 AI와 필드 사냥 | [시스템_리스트.html — 전투 메커니즘 > 어그로·타겟팅, 280~282줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:280), [PvE 콘텐츠 > 일반 필드 사냥, 299~301줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:299) | 기존 공격·체력·주목·회피를 실제 적과의 전투에 사용 | 적 1종의 감지→추적→공격→복귀·처치·재등장. 위협 수치와 다인 대상 선택은 후속 |
| 사망·부활 | [시스템_리스트.html — 전투 메커니즘 > 부활 및 사망 패널티, 290~292줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:290) | 기존 체력 소진 이벤트를 플레이어 행동·복귀에 연결 | 사망 시 조작 제한과 거점 부활. 경험치 손실·장비 손상 수치는 별도 결정 |
| 아이템·가방·전리품 | [시스템_리스트.html — 장비·소모품·재료·채집, 129~194줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:129), [일반 필드 사냥, 299~301줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:299), [조각상_시스템_문서_v3.docx — 3-3-3 제작 불가 지역 및 상황, 문단 214](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/조각상_시스템_문서_v3.txt:533). 가방 구조와 저장 방식은 구현 제안 | 의뢰 보상·채집·제작이 공통으로 사용할 기반 | 아이템 정의·수량·획득/소비·용량·보관과 재실행 복원. 가방 구조는 구현 제안 |
| 경험치·레벨·기본 능력치 | [시스템_리스트.html — 스탯 > 기본 스탯 배분·스탯 성장, 60~71줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:60), [캐릭터 성장 > 레벨 및 경험치 시스템, 78~80줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:78) | 기존 피해 계산과 무보상 의뢰에 성장 결과 연결 | 경험치 획득·레벨 상승·능력치 반영. 레벨 상한과 자유 배분 범위는 별도 결정 |
| NPC 대화·일반 의뢰·보상 | [시스템_리스트.html — 퀘스트 > 메인·서브·히든 퀘스트, 320~328줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:320), [콘텐츠_리스트.html — 퀘스트 > 일반·연속 퀘스트, 395~401줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/콘텐츠_리스트.txt:395) | 단일 훈련 의뢰와 주민 인사를 확장 | NPC 1명의 대화·수락·처치/수집 목표·완료 보상, 여러 의뢰 기록. 대화 UI와 첫 의뢰 내용은 새 제안 |
| 장비 착용·회복 소모품 | [시스템_리스트.html — 스탯과 장비 연동, 69~71줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:69), [소모품 > 포션·음식 버프, 159~166줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:159) | 무기 연출과 체력에 실제 아이템 효과 연결 | 무기/방어구 교체와 HP 회복약 1종. 강화·세공·각인 전체는 후속 |

첫 사냥을 시연하는 순서와 시스템 개발 순서는 다를 수 있다. 적·사망 처리를 먼저 확인하고, 보상 지급 전에는 아이템·성장·저장 기반을 연결한다. 보상 중복 지급과 가방 부족 처리도 함께 정한다.

## 게임의 특징을 만들 기능

| 후보 | 원문에 있는 사양·항목 | 현재 구현과 연결 | 제안하는 첫 범위 |
|---|---|---|---|
| 가드·패리·경직 | [콘텐츠_리스트.html — 전투 메커니즘 > 핵심 메커니즘 > 가드·패리 / 스태거, 341~345줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/콘텐츠_리스트.txt:341) | 기존 타격·회피에 방어 판단 추가 | 적의 예고 공격 1개와 가드 또는 패리 중 하나부터 검증. 판정 시간·자원 소모·경직 길이는 새 설계 필요 |
| 활성 스킬·재사용 대기시간·상태이상 | [시스템_리스트.html — 스킬 > 액티브 스킬, 258~260줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:258), [전투 메커니즘 > 상태이상·전투 속도, 283~289줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:283) | 일반 공격 외 전투 선택지 추가 | 스킬 1개·자원 소모·재사용 대기시간, 상태이상 1종. 직업 전체 구현은 후속 |
| 채집·생활 제작 | [시스템_리스트.html — 재료·채집 > 채집 종류 및 도구·숙련도, 180~194줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:180), [생산·제작, 497~511줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:497), [경제흐름도 - 마인드맵.html — 연결 목록 > 채집→제작재료→생산 직업, 93~102줄](<D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/경제흐름도 - 마인드맵.txt:93>) | 현재 필드에 전투 외 활동과 재료 사용처 추가 | 채집 1종→재료 보관→레시피 1종 제작. 직업 수와 전체 경제는 확정하지 않음 |
| 조각상 카드 제작 | [조각상_시스템_문서_v3.docx — 문단 249~360 선택지 규칙](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/조각상_시스템_문서_v3.txt:615), [문단 385~420 완료 결과 확정](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/조각상_시스템_문서_v3.txt:977), [3-3-4 제작 중지 및 재개, 문단 222 이후](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/조각상_시스템_문서_v3.txt:549) | 가방·재료·제작·입력 제한을 결합하는 핵심 콘텐츠 | 조각상 1종·세 번의 카드 선택·결과 보관. 중지 시 진행/제시 카드 보존도 포함. 확률표와 등급은 채택 검토 필요 |
| 조각상 배치·감상·수리 | [조각상_시스템_문서_v3.docx — 문단 444~448 마당 배치·효과](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/조각상_시스템_문서_v3.txt:1153), [문단 472 내구도 소진](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/조각상_시스템_문서_v3.txt:1231), [5-5 수리, 문단 501~510](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/조각상_시스템_문서_v3.txt:1357), [7장 감상, 문단 523~532](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/조각상_시스템_문서_v3.txt:1427) | 제작 결과에 실제 사용처 부여 | 시험용 마당의 배치/회수·효과 1종·감상·수리. 시험용 마당은 범위 축소 제안. 내구도 감소 방식·0 효과·중첩을 먼저 결정 |
| 탐험·도감·숨겨진 의뢰 | [콘텐츠_리스트.html — 탐험 > 탐험 요소·보상, 450~462줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/콘텐츠_리스트.txt:450), [도감, 490~496줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/콘텐츠_리스트.txt:490), [히든 퀘스트, 401줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/콘텐츠_리스트.txt:401) | 기존 필드와 의뢰 저장에 발견 기록 추가 | 발견 지점·기록 UI·조건부 의뢰 각 1개. 첫 장소와 발동 조건은 새 콘텐츠 제안 |
| 낮밤에 따른 콘텐츠 변화 | [시스템_리스트.html — 일반 필드 사냥, 299~301줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:299), [환경·날씨 > 낮밤·야간 콘텐츠, 383~388줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:383), [콘텐츠_리스트.html — 날씨별 채집·야간 몬스터, 463~470줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/콘텐츠_리스트.txt:463) | 낮밤 시계와 야간 변경 이벤트는 구현됨. 전투·보상 규칙은 미연결 | 야간 전용 출현 또는 채집 조건 한 가지. 비·계절·전체 날씨는 후속 |
| 초반 스토리 의뢰 묶음 | [메인스토리_시놉시스_v2.docx — 제1부 세라보그와 수련의 시작, 문단 45·표 46](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/세계관/메인스토리_시놉시스_v2.txt:201), [문단 75~78 기초 수련·전투/생산·첫 동행](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/세계관/메인스토리_시놉시스_v2.txt:369) | 훈련 의뢰를 세계관 진입 경험으로 확장 | 현재 필드에서 검증할 짧은 대화→전투→생활→보고 흐름을 새로 구성. 현재 맵을 세라보그로 확정하거나 전 대륙 제작을 전제하지 않음 |

## 규모를 나누어 준비할 기능

| 후보 | 기획 근거 | 선행 조건과 첫 검증 제안 |
|---|---|---|
| 온라인 협동·파티 | [시스템_리스트.html — 소셜·커뮤니티 > 파티 시스템, 482~484줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:482), [생산·제작 > 협동 제작, 506~508줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:506). 서버 권한·저장·동기화의 구체적 구조는 기술 제안 | 서버 권한의 이동·타격·체력·보상·영속 저장을 소규모로 조기 검증. 구조·인증·동기화 방식은 원문에 없는 기술 제안이며 현재 코드에서 완성된 온라인 흐름은 확인하지 못함 |
| 소규모 던전·네임드 보스 | [시스템_리스트.html — PvE 콘텐츠 > 던전·레이드·월드 보스·네임드 몬스터, 302~313줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:302) | 적 AI·전투·보상 이후 짧은 구역과 보스 1종. 그룹 정원은 문서 간 차이를 결정한 뒤 적용 |
| 거래소·개인 상점·제작 의뢰 | [시스템_리스트.html — 경제·거래 > 거래소 시스템, 233~248줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:233), [제작 의뢰, 509~511줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:509), [인게임 경제 > 거래소·노점, 524~526줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:524) | 서버 아이템 소유권·재화·거래 기록과 경제 규칙 이후. 수수료·시세를 원문 예시로 고정하지 않음 |
| 길드·납품·오대 결계전 | [시스템_리스트.html — 길드, 449~457줄](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/시스템_리스트.txt:449), [길드콘텐츠_오대결계전_기획서.docx — 문단 4·21 / 표 24 구성](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/길드콘텐츠_오대결계전_기획서.txt:7), [4-2 납품, 문단 59~60](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/길드콘텐츠_오대결계전_기획서.txt:163), [5-1~5-2 연결·중립화, 문단 69~77](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/길드콘텐츠_오대결계전_기획서.txt:183) | 길드·서버 저장·동시 처리 이후. 연결된 타일의 점령/중립화와 납품부터 별도 시험. 전체 5길드·51타일 운영은 후속 |
| 무투 대전·명장 조각제 | [월간대회_1_무술대회_기획서.docx — 3-1 공통 결투 원칙, 문단 26~31](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/월간대회_1_무술대회_기획서.txt:63), [4-1 토너먼트, 문단 53~62](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/월간대회_1_무술대회_기획서.txt:117), [월간대회_2_조각상대회_기획서.docx — 3-1 공통 룰, 문단 25~38 / 표 32·34](D:/Portfolio/UnrealProjects/MMO/Docs/Planning/Extracted/월간대회_2_조각상대회_기획서.txt:61) | 전투/조각상·서버 판정·참가·결과 저장 이후. 첫 검증은 개별 경기/대표작 판정으로 축소. 예측·관전·월간 운영은 후속 |

## 추천 진행안

- 당장 플레이를 늘리는 경로: 적 1종과 사망·부활 → 가방·전리품·경험치 → NPC 보상 의뢰 → 장비·소모품.
- 작품의 특징을 보여주는 경로: 채집 1종 → 조각상 카드 제작 → 배치·감상 → 조각상 도감.
- 온라인 MMORPG가 목표라면 서버 권한·저장·2인 동기화 검증을 위 경로의 초반에 배치한다. 단독 실행 기능을 모두 완성한 뒤 일괄 전환하는 순서는 권하지 않는다.
- 일일 의무·대규모 전쟁·전체 직업·전체 대륙은 첫 구현 범위에 넣지 않는다. 공식 경쟁·낮은 피로도 방향을 유지하고 보류 후보를 확정 사양으로 올리지 않는다.

## 참고 자료

- [시스템 리스트 원문 추출](Extracted/시스템_리스트.txt), [콘텐츠 리스트 원문 추출](Extracted/콘텐츠_리스트.txt), [경제 연결도 원문 추출](Extracted/경제흐름도%20-%20마인드맵.txt)
- [조각상 v3 원문 추출](Extracted/조각상_시스템_문서_v3.txt), [메인스토리 v2 원문 추출](Extracted/세계관/메인스토리_시놉시스_v2.txt)
- [길드·대회 요약과 원문 연결](GUILD_AND_COMPETITIONS.md), [게임 방향](GAME_DIRECTION.md), [확인 사항](OPEN_QUESTIONS.md)
- 현재 구현: [전투](../Combat/README.md), [훈련 의뢰](../Quests/Training/README.md), [낮밤](../Environment/README.md)

후속 작업 목록의 UI 완전 제외 모드 보류 기록은 2026-10-19 당시 상태다. 현재 사용자 개발 메모와 스크린샷 모드 구현 문서의 완료 기록을 우선한다.
