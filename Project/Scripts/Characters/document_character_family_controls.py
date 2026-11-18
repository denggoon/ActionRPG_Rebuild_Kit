"""실제 패키지 검수 뒤 공통 체형 UI와 단축키의 사용법·구현 설명을 보관한다."""
import json,shutil
from pathlib import Path

root=Path(__file__).resolve().parents[2]
package=root/'Saved/WithPlayerPackage/Windows/MMO'
result=package/'Saved/PlayerAppearanceVerification.json'
assert result.stat().st_mtime>(package/'Content/Paks/MMO-Windows.utoc').stat().st_mtime
raw=result.read_bytes()
validation=json.loads(raw.decode('utf-16' if raw.startswith(b'\xff\xfe') else 'utf-8-sig'))
assert validation['passed'] and len(validation['checks'])>=120,'캐릭터 UI와 실제 단축키 검사를 통과해야 한다.'
validation['conditions']={'fps_limit':60,'offscreen':True,'keyboard_route':'Slate → Enhanced Input → 캐릭터 표현 컴포넌트'}
folder=root/'Docs/Characters/With'
(folder/'family-controls-runtime-verification.json').write_text(json.dumps(validation,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
images=folder/'Preview/FamilyControls';images.mkdir(parents=True,exist_ok=True)
for image in (package/'Saved/PlayerAppearanceVerification').glob('*SelectionPanel*.png'):
    shutil.copy2(image,images/image.name)

def append_once(path,heading,body):
    if heading not in path.read_text(encoding='utf-8-sig'):
        with path.open('a',encoding='utf-8') as stream:
            stream.write('\n\n'+heading+'\n\n'+body+'\n')

append_once(folder/'README.md','## 2026-11-06 공통 체형 선택 UI와 F5·F6',
'''서윤·위드 탭 아래에 동일한 3.5·4·4.3·4.5등신 카드와 큰 미리보기를 표시한다. 현재 서윤은 4.5등신만 선택할 수 있고 나머지는 리소스 준비 중으로 비활성화한다. 없는 모델의 비율을 임의로 바꿔 제공하지 않는다.

- F5: 사용 가능한 서윤 체형을 순환한다. 지금은 어느 캐릭터에서든 서윤 4.5등신으로 전환하며, 이미 서윤이라면 현재 상태를 유지한다.
- F6: 위드 3.5 → 4 → 4.3 → 4.5 → 3.5등신으로 순환한다. 서윤에서 처음 누르면 위드 3.5등신을 선택한다.
- 키를 길게 눌러도 한 번만 전환한다. UI를 열지 않고 선택하며 선택값을 저장한다. 로딩 중 입력을 다시 받으면 마지막 요청을 기준으로 순환한다.
- 지상 정지 상태에서 적용한다. 이동·공중·전투·가드·회피·사망 중에는 전환하지 않으며 패널·도움말·지도·촬영 모드·콘솔·텍스트 편집 중 입력도 차단한다. 기본 대기 제스처는 키 입력 활동으로 취소한다.
- F1 도움말의 ‘개발·테스트’ 탭에 F5·F6를 표시한다. 패널에서 캐릭터 탭을 바꾸는 것은 미리보기이며 ‘선택 적용’ 전에 실제 캐릭터는 바뀌지 않는다.

향후 서윤 리소스를 추가하면 대응 프로필을 _profiles에 등록하고 체형별 모션·썸네일을 연결한다. GetBodyProfile이 등록된 프로필만 UI·단축키 후보로 읽는다. 기존 서윤 4.5등신 프로필 DA_Player_Seoyoon은 저장 호환성을 위해 유지한다. 실행 검사는 family-controls-runtime-verification.json, 두 탭의 실제 화면은 Preview/FamilyControls에 보관한다.''')
append_once(root/'Docs/Updates/README.md','## 추가 — 2026.11.06 캐릭터 공통 선택 화면과 체형 단축키',
'''- 캐릭터 선택 화면을 서윤·위드 탭, 체형 카드, 큰 미리보기의 동일한 디자인으로 정리했습니다. 미제공 서윤 체형은 준비 중으로 표시하며 현재 4.5등신만 선택할 수 있습니다.
- UI를 열지 않고 F5로 서윤 체형, F6로 위드 체형을 순환할 수 있습니다. 마지막 체형 다음에는 처음으로 돌아옵니다. 현재 F5는 서윤 4.5등신으로 전환합니다.
- 선택은 저장되며 키를 길게 눌러도 반복 전환하지 않습니다. 이동·전투 중에는 적용을 제한하고 설정·도움말·콘솔 등의 입력과 분리했습니다.
- F1 도움말에 두 단축키의 사용법을 추가했습니다.''')
append_once(root/'Docs/IMPLEMENTATION_PROMPTS.md','## 2026-11-06 서윤·위드 공통 UI와 체형 전환 키',
'''- 요청: 서윤도 향후 위드와 같은 등신별 모델을 제공할 예정이므로 선택 UI를 시안과 같은 공통 디자인으로 구성한다.
- 요청: UI를 열지 않고 F5로 서윤 체형, F6로 위드 체형을 전환한다.
- 현재 자료: 서윤은 4.5등신만 있으므로 다른 서윤 체형은 비활성 상태로 구분하고 실제 제공된 모델만 순환한다.''')
append_once(root/'Docs/RebuildKit/RESOURCE_CONTRACTS.md','## 캐릭터별 체형 등록과 단축키 — 2026-11-06',
'''F5·F6는 IA_SeoyoonBody·IA_WithBody이며 IMC_Development에 연결한다. GameplayInputBindings의 액션 이름·열거 순서를 함께 유지한다. GetBodyProfile은 _profiles에 등록된 DA_Player_Seoyoon_3_5/4_0/4_3과 DA_Player_With_3_5/4_0/4_3/4_5 이름을 체형에 매핑한다. 기존 서윤 4.5등신은 DA_Player_Seoyoon을 사용한다. 없는 체형의 프로필을 미리 등록하지 않는다. 새 모델에는 독립 골격·모션·접지·손잡이·재질·썸네일을 연결하고 저장 ID를 유지한다. 동일 이름의 빈 프로필만 추가하는 것은 모델 지원이 아니다.''')

path=root/'Docs/Explanations/content.json'
doc=json.loads(path.read_text(encoding='utf-8-sig'))
article=next(row for row in doc['articles'] if row['id']=='player-character-selection')
step={'title':'공통 체형 카드와 키 순환','detail':'서윤·위드 탭은 같은 네 체형 카드와 미리보기 구조를 사용한다. PlayerAppearanceComponent의 GetBodyProfile이 실제 등록된 프로필만 선택 가능으로 판단해 미제공 서윤 모델을 비활성화한다. F5·F6의 Input Action은 IMC_Development에서 읽으며 Started 입력만 다음 체형 요청으로 사용한다. CycleFamily는 해당 캐릭터의 사용 가능한 체형 목록에서 다음 항목을 고른다. 비동기 준비가 끝난 뒤 ApplyPrepared로 적용하고 저장한다. 준비 중 다음 키를 누르면 대기 중인 후보를 기준으로 순환하고, UI 미리보기 요청은 대기 중인 자동 적용을 취소한다. 로딩 완료 시에도 지상 정지·전투 상태를 다시 확인해 실패한 전환을 강제하지 않는다. 도움말은 실제 매핑에서 F5·F6를 읽는다.'}
article['steps']=[row for row in article['steps'] if row['title']!=step['title']]+[step]
history={'date':'2026-11-06','change':'서윤·위드 공통 선택 UI와 미제공 체형 처리, F5·F6 비동기 순환·입력 차단 설명 추가'}
if history not in article['history']:
    article['history'].append(history)
for report in ['Docs/Characters/With/family-controls-runtime-verification.json','Docs/InputMigration/assets.json']:
    if report not in article['checks']:
        article['checks'].append(report)
article['reviewed']='2026-11-06';doc['updated']='2026-11-06'
path.write_text(json.dumps(doc,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')

manifest=json.loads((root.parent/'MMO_REBUILD_KIT/Manifest.json').read_text(encoding='utf-8-sig'))
path=root/'Docs/RebuildKit/final-verification.json'
audit=json.loads(path.read_text(encoding='utf-8-sig'))
audit.update({'reviewed':'2026-11-06','validation':manifest['validation'],'restore_signature':manifest['restore_signature'],
              'game_package_checks':{'player_appearance':len(validation['checks']),'passed':True,'report':'Docs/Characters/With/family-controls-runtime-verification.json'}})
path.write_text(json.dumps(audit,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
print('CHARACTER_FAMILY_CONTROLS_DOCUMENTED',len(validation['checks']))
