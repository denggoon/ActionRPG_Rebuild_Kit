"""새 배경의 패키지 검증을 확인한 뒤 변경 이력과 구현 설명을 누적한다."""
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1]
folder = root / 'Docs/Porting/MainSet31'
verification = folder / 'Verification'
systems = json.loads((verification / 'systems-execution.json').read_text(encoding='utf-8-sig'))
assert systems['passed']
for name in ['Training', 'Dodge', 'Targeting', 'DirectionalDamage', 'Quest', 'QuestRestore', 'IdleReturn', 'AmbientNpcs', 'ConsoleInput', 'EnhancedInput']:
    receipt = json.loads((verification / (name + 'Execution.json')).read_text(encoding='utf-8-sig'))
    assert receipt['passed'], name

def append(path, heading, body):
    text = path.read_text(encoding='utf-8')
    if heading not in text:
        path.write_text(text.rstrip() + '\n\n' + heading + '\n\n' + body.strip() + '\n', encoding='utf-8')

append(root / 'Docs/Updates/README.md', '## 배경 업데이트 — 2026.10.29 MainSet31', '''
- 기본 배경을 MainSet14에서 동료에게 전달받은 Main_set31 기반 레벨로 교체했습니다. 이전 레벨은 복구용으로 보존했습니다.
- 기존 PC·전투·가드·킥·주민 12명·훈련 대상 3개·의뢰·조작·설정 UI를 이어서 사용할 수 있습니다.
- 새 배경에 TOD·날씨·등불·화로·창문 점등을 연결하고, 수면 반응 자료와 미니맵·월드맵 이미지를 새 지형 기준으로 갱신했습니다.
- 그래픽 설정에서 원본 지형색으로 돌아갈 때 현재 맵의 텍스처를 복원하도록 개선했습니다. 지도 생성의 텍스처 감마 오류를 수정했습니다.
- 새 배경의 레이트레이싱 데이터 규모에 맞게 지오메트리 풀 예산을 조정했습니다. 실제 성능은 해상도·그래픽 설정·장치에 따라 달라집니다.
''')
append(root / 'Docs/IMPLEMENTATION_PROMPTS.md', '## 2026-10-29 Main_set31 배경 교체와 기존 기능 보존', '''
- 동료에게 받은 `D:/Portfolio/UnrealProjects/Unreal Projects_57/gg/Content/Main_set31.umap`를 MMO에 편입해 MainSet14_MMO 대신 기본 배경으로 사용합니다.
- 맵 배경만 교체하며 여태 구현한 기능을 보존합니다. 필요한 절차를 설명하고 실제 편입·연결·패키지 검증을 수행합니다.
- 원본 gg의 에셋과 플러그인 설정을 변경하지 않고 이전 MMO 레벨도 보관합니다.
''')

path = root / 'Docs/Explanations/content.json'
data = json.loads(path.read_text(encoding='utf-8'))
data['updated'] = '2026-10-29'
article = {
    'id': 'background-main-set31', 'title': 'MainSet31 배경 편입과 게임 기능 보존',
    'summary': '배경 에셋의 참조를 분리하고 기존 플레이·환경·지도 기능을 새 레벨에 연결한다.',
    'goal': '받은 배경의 모습을 보존하면서 전투·주민·환경·UI를 계속 사용할 수 있게 한다.',
    'status': '구현됨', 'reviewed': '2026-10-29',
    'steps': [
        {'title': '원본과 현재 레벨 조사', 'detail': 'UE 5.7의 gg를 저장 없이 열어 Main_set31의 의존성 778개와 배치를 조사한다. 현재 MMO의 주민·모션·환경 연결도 별도로 기록한다. 원본의 플러그인 요청을 MMO의 실행 의존성으로 그대로 복사하지 않는다.'},
        {'title': '작업 사본에서 참조 분리', 'detail': '파일 해시가 같은 기존 228개를 재사용하고 나머지 550개는 상위 참조까지 포함해 Backgrounds/MainSet31 경로로 분리한다. UE 5.8의 AssetRenameData와 AssetTools로 참조를 함께 저장한 뒤 새 프로세스에서 유효성을 확인한다. 파일 이름만 바꾸면 내부 참조가 남으므로 엔진의 이름 변경 API를 사용한다.'},
        {'title': '배경과 플레이 레벨 구분', 'detail': '편입한 배경을 MainSet31_MMO로 저장하고 기존 게임 모드·시작점·주민 12명·훈련 대상 3개를 연결한다. 주민은 현재 메시·재질·대기·인사 모션을 유지하며 배경 원본의 정적 NPC와 플레이어 견본은 게임에서 제외한다. 기존 MainSet14_MMO 파일은 수정하지 않는다.'},
        {'title': '맵별 환경과 지도 재생성', 'detail': '기존 TOD 프로필을 새 이름으로 복제하고 새 맵의 태양·하늘·안개·후처리와 생활 조명을 연결한다. 새 수면에서 삼각형 자료를 추출해 물튀김·강수 접촉·깊이 감속이 같은 높이를 사용하게 한다. 새 Landscape의 실제 화면을 정사영 캡처해 지도 이미지와 월드 좌표 범위를 저장한다.'},
        {'title': '원본 표현과 카메라 보존', 'detail': '그래픽 스타일을 원본으로 복원할 때 현재 지형 재질의 흙·잔디 텍스처를 읽는다. 지도 텍스처는 sRGB 설정과 소스 감마를 맞춘 뒤 압축한다. 새 나무와 이전 나무의 잎 영역 8개를 합쳐 두 레벨의 실루엣 처리를 보존한다. 카메라·입력·그래픽·사용자 프리셋 자료는 기존 기능을 계속 사용한다.'},
        {'title': '패키지에서 기능 확인', 'detail': '기본 게임 맵·에디터 시작 맵·쿠킹 대상 맵을 함께 변경한다. 실제 새 맵에서 전투·주목·의뢰·주민·입력·가드와 그래픽·촬영·도움말·HUD·지도·TOD·날씨·수중 반응·나무 가림을 검사한다. 실행 파일 해시와 결과를 보관하고 통과한 패키지만 배포한다.'}
    ],
    'modules': [
        {'file': 'Scripts/inspect_main_set31.py', 'role': '원본 종속 파일과 현재 MMO의 기능 바인딩을 조사한다.'},
        {'file': 'Scripts/prepare_main_set31_migration.py', 'role': '파일 해시를 비교하고 충돌하는 에셋의 경로 분리 계획을 만든다.'},
        {'file': 'Scripts/integrate_main_set31.py', 'role': '새 배경에 게임 모드·주민·훈련·환경을 배치한다.'},
        {'file': 'Source/MMOEditor/WorldMapEditorLibrary.cpp', 'role': '새 지형을 캡처해 좌표와 이미지가 일치하는 지도를 만든다.'},
        {'file': 'Source/MMOEditor/TreeSilhouetteEditorLibrary.cpp', 'role': '각 레벨의 나무 잎 영역을 추출하고 이전 자료와 합친다.'},
        {'file': 'Source/MMO/TestLevelCharacter.cpp', 'role': '현재 지형의 원본 텍스처를 기억하고 그래픽 설정 복원에 사용한다.'}
    ],
    'stack': [
        {'name': 'Asset Registry·SHA-256', 'role': '종속 관계와 원본 보존 여부를 확인하고 공용 파일 재사용과 새 경로 분리를 결정한다.'},
        {'name': 'Unreal Python·AssetTools·UE 5.8 직렬화', 'role': '독립 작업 사본에서 저장 경로와 에셋 내부 참조를 함께 갱신한다.'},
        {'name': 'Data Asset·SceneCapture2D·FImageView', 'role': 'TOD·수면·지도 좌표를 레벨별로 저장하고 픽셀 감마가 일치하는 지도 텍스처를 생성한다.'},
        {'name': '쿠킹 패키지 회귀 검사', 'role': '에디터에서 보이는 것과 실제 배포 실행 파일의 동작을 구분해 확인한다.'}
    ],
    'example': '기존 설정 패널에서 비를 켜면 새 맵에서도 같은 날씨 모듈을 사용한다. 물 반응은 DA_MainSet31_MMO를 읽고 새 강 표면에서 생성한다. 미니맵은 T_MainSet31_MMO를 읽으므로 북쪽의 성곽과 동쪽 추가 배경도 실제 위치에 표시된다.',
    'cautions': [
        '배경 uMap 파일 하나만 복사하면 메시·재질·텍스처·블루프린트 참조가 누락될 수 있다.',
        '원본 에셋 778개와 이전 MMO 맵의 파일 보존 여부를 검사했다. 기존 맵을 패키지에서 다시 시작하려면 쿠킹 대상도 바꾸고 재패키징해야 한다.',
        '레이트레이싱 상주 데이터 약 188MB에 맞춰 풀 예산을 1024MB로 조정했다. 이는 모든 장치에서 같은 프레임 속도를 보장하는 설정이 아니다.',
        '받은 원본의 모델 내부 빈 면 등 기존 아트 특성은 일괄 재모델링하지 않는다. 새 맵의 충돌·가림·성능은 실제 이동 경로에서도 계속 확인해야 한다.'
    ],
    'debug': [
        '기본 맵이 바뀌지 않으면 DefaultEngine.ini의 게임·에디터 맵과 DefaultGame.ini의 MapsToCook를 함께 확인한다.',
        '주민이 겹치면 정적 원본의 AmbientNpcSource 및 editor-only 설정과 플레이용 AmbientNpcActor를 구분한다.',
        '물 효과나 지도가 없으면 현재 맵 이름과 DA_MainSet31_MMO·T_MainSet31_MMO 경로를 확인한다.',
        '스타일 복원 시 흙색이 달라지면 현재 Landscape 재질의 L1 Albedo와 실제 복원 텍스처를 비교한다.',
        '검증 실패는 생성된 JSON과 같은 실행 파일의 로그로 확인한다. 과거 사양의 재질 포인터나 PC 내부 접근을 정상으로 보던 검사를 현재 사양과 구분한다.'
    ],
    'checks': ['Docs/Porting/MainSet31/file-preservation.json', 'Docs/Porting/MainSet31/final-assets.json', 'Docs/Porting/MainSet31/Verification/systems-execution.json'],
    'references': ['Docs/Porting/MainSet31/README.md', 'Docs/Porting/MainSet31/migration-plan.json', 'Scripts/verify_background_package_31.ps1', 'Scripts/verify_main_set31_systems.ps1'],
    'history': [{'date': '2026-10-29', 'change': 'MainSet31 배경 편입, 기존 게임 기능 바인딩, 수면·지도·나무 데이터 재생성 및 패키지 확인 흐름을 설명했다.'}]
}
existing = next((a for a in data['articles'] if a['id'] == article['id']), None)
if existing:
    article['history'] = existing['history']
    data['articles'][data['articles'].index(existing)] = article
else:
    data['articles'].append(article)
path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')

memo = root / 'Docs/DEVELOPMENT_MEMO.md'
text = memo.read_text(encoding='utf-8')
text = '\n'.join(line for line in text.split('\n') if not ('동료에게 받은' in line and 'gg.uproject' in line))
entry = '- 2026-10-29: 동료의 Main_set31 배경을 MainSet31_MMO로 편입하고 기존 게임 기능·환경·지도에 연결했다. 이전 MainSet14_MMO는 보존한다. [편입 절차와 검증](Porting/MainSet31/README.md) 참고.'
if entry not in text:
    text = text.replace('## 구현 완료', '## 구현 완료\n\n' + entry)
memo.write_text(text, encoding='utf-8')
print('MAIN31_DOCUMENTS_UPDATED')
