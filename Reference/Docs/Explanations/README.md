# 구현 설명 작성 방법

이 문서는 주니어 개발자가 프로젝트의 실제 구현을 따라 읽도록 돕는다. 코드에서 설명을 자동 추론하는 기능은 없다. 작성자가 실제 코드와 에셋을 확인한 뒤 원본을 갱신한다.

## 파일과 생성

- 원본: `content.json`
- 생성기: `Scripts/generate_explanations_html.mjs`
- 결과: `Docs/Explanations/explanations.html`
- 프로젝트 루트와 패키지 복사: `Scripts/sync_package_documents.ps1`

프로젝트 루트에서 `node Scripts/generate_explanations_html.mjs`를 실행한다. 생성기는 문서 구조와 참조 파일 존재를 검사한다. HTML을 직접 편집하면 다음 생성 시 사라진다.

## 기능을 완료했을 때

1. 기존 articles 항목을 갱신하거나 고유 id로 새 항목을 추가한다.
2. 목적과 처리 흐름을 설명하고 각 모듈 및 기술이 필요한 이유를 적는다.
3. 실제 값 또는 상황을 사용한 예, 제한, 문제를 좁혀 가는 순서를 적는다.
4. modules, checks, references에 프로젝트 기준 파일 경로를 등록한다.
5. reviewed와 history를 갱신한다. 과거 기록은 유지한다.
6. 설명 보완 예정 목록과 미구현 목록의 상태를 검토한다.
7. HTML 생성 후 화면과 검색을 확인하고 문서를 동기화한다.

## articles 항목 형식

기존 항목을 본보기로 사용한다. id, title, summary, goal, status, reviewed, steps, modules, stack, example, cautions, debug, checks, references, history를 작성한다.

- status는 실제 구현을 확인한 항목만 `구현됨`으로 기록한다.
- steps는 title과 detail로 처리 순서를 설명한다.
- modules는 file과 role로 코드의 책임을 설명한다.
- stack은 name과 role로 기술의 역할을 설명한다.
- cautions와 debug는 문자열 목록, checks와 references는 파일 경로 목록이다.
- history는 date와 change로 설명 변경 내역을 보존한다.

이미 구현됐으나 설명이 부족한 항목은 pendingDocumentation에, 아직 구현하지 않은 계획은 notImplemented에 기록한다. 검증 스크립트의 존재와 실제 실행 성공을 혼동하지 않는다. 성능이나 품질은 측정 근거 없이 보장하지 않는다.
