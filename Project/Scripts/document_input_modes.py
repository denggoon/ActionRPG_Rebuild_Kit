"""실제 패키지 검증 후 F12 입력 모드의 사용법과 구현 원리를 기록한다."""
import json,shutil
from pathlib import Path

root=Path(__file__).resolve().parents[1]
package=root/'Saved/WithPlayerPackage/Windows/MMO'

def read_json(path):
    raw=path.read_bytes()
    return json.loads(raw.decode('utf-16' if raw.startswith(b'\xff\xfe') else 'utf-8-sig'))

mode_path=package/'Saved/InputModeVerification.json'
regression_path=package/'Saved/PlayerAppearanceVerification.json'
assert min(mode_path.stat().st_mtime,regression_path.stat().st_mtime)>(package/'Binaries/Win64/MMO.exe').stat().st_mtime
modes=read_json(mode_path);regression=read_json(regression_path)
assert modes['passed'] and regression['passed'] and len(modes['checks'])>=32 and len(regression['checks'])>=125
folder=root/'Docs/InputModes';folder.mkdir(parents=True,exist_ok=True)
for name,data in [('runtime-verification.json',modes),('character-regression.json',regression)]:
    data['conditions']={'fps_limit':60,'offscreen':True}
    (folder/name).write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
old=folder/'Verification/initial-cooked-viewmode-limit.json'
if old.exists():
    old.write_text(json.dumps(read_json(old),ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
images=folder/'Preview';images.mkdir(parents=True,exist_ok=True)
for image in (package/'Saved/InputModeVerification').glob('*.png'):
    if image.stem!='EngineWireframe':
        shutil.copy2(image,images/image.name)

def append_once(path,heading,body):
    if heading not in path.read_text(encoding='utf-8-sig'):
        with path.open('a',encoding='utf-8') as stream:
            stream.write('\n\n'+heading+'\n\n'+body+'\n')

(folder/'README.md').write_text('''# F12 게임·언리얼 입력 모드

2026-11-06. 시작할 때 항상 게임 입력 모드다. F12로 전환하고 다시 F12로 복귀한다. 입력 모드는 저장하지 않는다. 이동·마우스 조작과 F11 전체화면은 공통으로 사용한다.

| 키 | 게임 모드 | 언리얼 모드 |
|---|---|---|
| F1 | 도움말 | 와이어프레임 |
| F2 | 아트풍 순환 | 무조명 |
| F3 | 카메라 프리셋 순환 | 기본 조명 |
| F4 | 배정 없음 | 디테일 조명 |
| F5 | 서윤 체형 순환 | 셰이더 복잡도 |
| F6 | 위드 체형 순환 | 배정 없음 |
| F7·F8·F10 | 기존 촬영·방향 전환 | 게임 기능 차단 |
| F9 | 배정 없음 | 엔진 스크린샷 |
| F11 | 전체화면 | 전체화면 |
| F12 | 언리얼 모드 진입 | 게임 모드 복귀 |

## 처리 흐름

게임용 Enhanced Input과 엔진의 DebugExecBindings가 같은 F5를 각각 처리하던 것이 원래 충돌 원인이다. Slate 입력 처리기가 엔진의 원래 배정을 플레이어 인스턴스에서 보관한 뒤 네이티브 자동 실행을 차단한다. 게임 모드는 기존 액션만 전달한다. 언리얼 모드는 보관한 F1~F10 배정의 명령만 엔진 ConsoleCommand 경로로 실행하고 게임 액션을 전달하지 않는다. F6처럼 원래 배정이 없는 F키는 아무 기능도 실행하지 않는다. F11은 뷰포트의 기존 전체화면 기능을 사용한다.

명령과 키의 표는 엔진 설정을 그대로 읽지만 실행 범위는 합의한 F1~F10 뱅크다. 별도 디버그 카메라로 플레이어 입력 소유권을 바꾸는 기능은 추가하지 않는다. 엔진 설치 파일이나 공용 클래스 기본값을 수정하지 않는다. 처리기가 종료되면 보관한 원래 배정을 해당 PlayerInput에 복원한다.

F12는 게임 매핑 컨텍스트 밖의 공통 경로에서 처리한다. 길게 눌러도 한 번만 전환한다. 전환할 때 입력 상태를 비우고 이미 누른 키는 놓을 때까지 다시 실행하지 않는다. 언리얼 모드 진입 직전의 ViewModeIndex를 보관하고 게임 복귀 때 엔진 SetViewMode로 복원한다. 카메라 프리셋·아트풍 값·체력은 변경하지 않는다.

콘솔·문자 편집·설정·도움말·월드맵·촬영·일시정지 중에는 F12 전환을 차단한다. 언리얼 모드에서 패널을 열어도 F키로 뒤의 화면을 바꾸지 않는다. 상태 배지는 언리얼 모드에서만 표시하고 도움말 버튼의 F1 안내도 현재 모드에 맞춘다.

## Development 패키지의 표시 지원

기본 쿠킹 설정에서는 ShaderComplexity와 Lit 외의 모드가 Lit으로 되돌아간다. 첫 실제 패키지 검사에서 F1·F2·F4의 이 제한을 확인했다. 프로젝트 DefaultEngine.ini의 공식 시작 설정 r.ForceDebugViewModes=1로 필요한 디버그 셰이더와 표시 지원을 포함했다. 이 설정은 시작 화면을 바꾸지 않으며 F12 전환 없이 디버그 키를 실행하지 않는다.

Shipping/Test에서는 엔진 명령 실행을 컴파일 조건으로 차단하고 엔진 SetViewMode의 Shipping 제한도 유지한다. 현재 기능의 검증 대상은 Windows Development 패키지다. 디버그 지원 포함은 쿠킹·셰이더·패키지 크기에 영향을 줄 수 있으므로 Shipping 구성은 별도로 검토한다.

## 검수 자료

- runtime-verification.json: 실제 키 입력, 표시 모드, F12 복귀, 키 반복·잔여 입력과 UI 입력 차단 검사.
- character-regression.json: 기존 캐릭터·체형·이동·전투·F5·F6 회귀 검사.
- Verification/initial-cooked-viewmode-limit.json: 공식 표시 지원 설정 전의 실패도 보존했다.
- Preview: 게임·셰이더 복잡도·복귀·도움말의 실제 패키지 화면.

와이어프레임의 화면 요청은 직후 F4 전환과 같은 검사 단계에 있어 캡처 파일에 디테일 조명이 기록됐다. 이 이미지는 와이어프레임의 화면 근거로 배포하지 않는다. 와이어프레임은 전환 후 실제 ViewModeIndex와 도움말 미실행 검사 결과를 근거로 기록한다.

키를 누른 뒤에는 캐릭터·프리셋 값뿐 아니라 GameViewportClient의 ViewModeIndex도 확인한다. 모드 플래그만 바뀌었다고 화면 검사를 통과한 것으로 간주하지 않는다.
''',encoding='utf-8')

append_once(root/'Docs/Updates/README.md','## 추가 — 2026.11.06 F12 게임·언리얼 입력 전환',
'''- 기본 실행 모드를 게임 입력으로 설정하고 F12로 언리얼 디버그 입력과 전환할 수 있게 했습니다.
- 게임 모드의 F2·F3·F5가 엔진 화면 표시 모드까지 함께 바꾸던 충돌을 제거했습니다.
- 언리얼 모드에서는 F1~F5 표시 전환과 F9 촬영을 사용하며, 게임 모드 복귀 시 진입 전 표시 상태를 복원합니다. 이동·마우스·F11 전체화면은 공통입니다.
- 키 유지에 따른 반복 전환과 모드 변경 전의 잔여 입력을 차단하고, 설정·도움말·콘솔 등에서는 모드 전환을 막았습니다. 상태 표시와 도움말도 추가했습니다.
- Windows Development 패키지에 디버그 표시 지원을 포함했습니다. Shipping의 디버그 제한은 유지합니다.''')
append_once(root/'Docs/IMPLEMENTATION_PROMPTS.md','## 2026-11-06 F12 입력 모드 전환 구현',
'''- 요청: 승인한 계획대로 F12로 게임 전용 키와 언리얼 엔진 디버그 키를 전환한다. 기본값은 게임 입력 모드로 한다.
- 범위: F1~F10 입력 분리, F11 공통 전체화면, F12 공통 전환, 표시 복원, 잔여 키 처리, 모드 안내와 실제 패키지 검증.
- 확인: 쿠킹된 Development의 F1·F2·F4 제한을 실제 검사에서 확인하고 공식 프로젝트 표시 지원 설정을 포함했다. Shipping 제한을 우회하지 않는다.''')
append_once(root/'Docs/RebuildKit/RESOURCE_CONTRACTS.md','## F12 입력 모드 — 2026-11-06',
'''GameplayInputProcessor가 네이티브 디버그 배정을 보관하고 중복 실행을 차단한다. F12는 별도 Input Action이 없는 공통 키이며 기본 상태는 GameplayInputBindings의 false다. InputHelpWidget의 F12 안내를 함께 유지한다. DefaultInput.ini의 F1 기본 배정은 언리얼 모드용으로 보존한다. DefaultEngine.ini의 r.ForceDebugViewModes=1은 현재 Windows Development 패키지의 F1·F2·F4를 위해 필요하다. Shipping/Test의 실행 제한은 유지하며 실제 표시 검사는 -VerifyInputModes로 수행한다. 키트 파일 무결성과 독립 재구축 검증은 구분한다.''')

path=root/'Docs/Explanations/content.json';doc=read_json(path)
article={
 'id':'input-mode-routing','title':'F12로 게임 단축키와 언리얼 디버그 키 나누기',
 'summary':'기본은 게임 입력이며 F12로 F키의 처리 주체를 전환한다.',
 'goal':'체형 변경과 셰이더 복잡도가 같은 F5에서 동시에 실행되는 충돌을 없애고 개발용 표시 기능을 선택적으로 사용한다.',
 'status':'구현됨','reviewed':'2026-11-06',
 'steps':[
  {'title':'원래 엔진 배정 보관','detail':'PlayerInput 인스턴스의 DebugExecBindings를 복사하고 네이티브 자동 실행을 비활성화한다. Slate에서 다시 InputKey를 호출해도 엔진 명령이 따라 실행되지 않도록 하는 장치다. 엔진 파일이나 공용 기본 객체는 수정하지 않으며 처리기 종료 때 원래 인스턴스 배정을 복원한다.'},
  {'title':'기본 게임 모드','detail':'GameplayInputBindings의 모드 값은 false로 초기화하며 설정 파일에 저장하지 않는다. F2·F3·F5·F6은 기존 Enhanced Input 액션으로만 전달한다. 현재 게임 기능이 없는 F키는 엔진으로 넘기지 않는다.'},
  {'title':'언리얼 모드','detail':'F12는 매핑 컨텍스트보다 앞의 공통 경로에서 처리한다. 언리얼 모드에서는 원래 F1~F10 배정과 보조 키 조건을 확인해 해당 엔진 명령을 실행하고 게임 액션을 차단한다. 기본 배정이 없는 F6·F7·F8·F10은 게임 기능도 실행하지 않는다. F11은 기존 뷰포트 전체화면 기능을 공통으로 사용한다.'},
  {'title':'안전한 전환과 복귀','detail':'키 반복은 무시하고 전환할 때 눌린 입력을 정리한다. 이미 누른 키는 해제 전까지 재실행하지 않는다. 진입 직전 ViewModeIndex를 보관하고 복귀 때 SetViewMode로 되돌린다. 아트풍·카메라 값·체력은 같은 플레이어에 유지된다.'},
  {'title':'UI와 문자 입력 우선','detail':'콘솔·편집 필드·설정·도움말·지도·촬영·일시정지에서는 F12 전환을 막는다. 언리얼 모드 상태 배지만 지속 표시하며 도움말 버튼의 F1 표기도 모드에 맞춘다. 모드 자체를 다음 실행에 저장하지 않는다.'},
  {'title':'패키지의 공식 디버그 표시 지원','detail':'쿠킹된 빌드는 기본적으로 ShaderComplexity와 Lit 외의 표시 모드를 제한한다. 실제 검사에서 F1·F2·F4가 Lit으로 돌아가는 것을 확인했다. 프로젝트 시작 설정 r.ForceDebugViewModes=1로 필요한 지원을 포함하고 다시 쿠킹했다. Shipping/Test에서는 명령 경로를 차단하고 엔진의 SetViewMode 제한도 유지한다.'}
 ],
 'modules':[{'file':'Source/MMO/GameplayInputProcessor.cpp','role':'모드 전환·엔진 배정 보관·입력 소유권·표시 복원'},
 {'file':'Source/MMO/GameplayInputBindings.cpp','role':'기본 게임 상태와 언리얼 모드의 게임 F키 액션 차단'},
 {'file':'Source/MMO/TestLevelHUDHelp.cpp','role':'현재 모드 배지와 도움말 버튼 안내'},
 {'file':'Source/MMO/InputHelpWidget.cpp','role':'F12 사용법과 두 모드의 차이 표시'},
 {'file':'Config/DefaultEngine.ini','role':'쿠킹된 Development의 공식 디버그 표시 지원'},
 {'file':'Source/MMO/InputModeVerificationComponent.cpp','role':'키 입력과 실제 ViewModeIndex를 함께 검사'}],
 'stack':[{'name':'Slate IInputProcessor','role':'F12 공통 키를 처리하고 UI 포커스·키 반복·키 해제를 제어'},
 {'name':'Enhanced Input','role':'게임 모드에서 기존 Input Action과 매핑 유지'},
 {'name':'UPlayerInput·DebugExecBindings·ConsoleCommand','role':'엔진 배정을 보관하고 선택한 F키 명령만 실행'},
 {'name':'UGameViewportClient·ViewModeIndex','role':'실제 표시 모드 확인과 진입 전 화면 복원'},
 {'name':'UMG·프로젝트 시작 CVar','role':'모드 안내와 Development 디버그 표시 지원'}],
 'example':'게임 모드에서 F5는 위드에서 서윤으로 바꾸며 화면 표시 모드는 Lit을 유지한다. F12 후 F5는 캐릭터를 유지한 채 ShaderComplexity로 바뀐다. 다시 F12를 누르면 진입 전 표시 모드와 게임 단축키로 돌아온다.',
 'cautions':['현재 검증 대상은 Windows Development다. Shipping/Test의 디버그 제한을 우회하지 않는다.','디버그 표시 지원은 셰이더 쿠킹과 패키지 크기에 영향을 줄 수 있다.','F12는 입력 모드만 바꾸며 프리셋이나 체형의 기본값을 바꾸지 않는다.','모드 플래그와 실제 표시 모드의 성공 여부를 별도로 확인한다.'],
 'debug':['게임 F5에서 화면도 바뀌면 네이티브 DebugExecBindings가 차단됐는지 확인한다.','언리얼 F1·F2·F4가 Lit으로 돌아가면 시작 CVar와 해당 설정으로 쿠킹했는지 확인한다.','F12가 반응하지 않으면 콘솔·문자 편집·설정·촬영 또는 일시정지 상태를 확인한다.','전환 전 누른 키가 해제되기 전까지 차단되는 것은 의도한 동작이다.'],
 'checks':['Docs/InputModes/runtime-verification.json','Docs/InputModes/character-regression.json','Docs/InputModes/Verification/initial-cooked-viewmode-limit.json'],
 'references':['Docs/InputModes/README.md','Docs/RebuildKit/RESOURCE_CONTRACTS.md'],
 'history':[{'date':'2026-11-06','change':'F12 입력 분리, 기본 게임 모드, 표시 복원과 실제 패키지 검증 설명 추가'}]
}
old=next((row for row in doc['articles'] if row['id']==article['id']),None)
if old:
    article['history']=old['history']+[row for row in article['history'] if row not in old['history']]
    doc['articles'][doc['articles'].index(old)]=article
else:
    doc['articles'].append(article)
doc['updated']='2026-11-06';path.write_text(json.dumps(doc,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')

manifest=read_json(root.parent/'MMO_REBUILD_KIT/Manifest.json')
path=root/'Docs/RebuildKit/final-verification.json';audit=read_json(path)
audit.update({'reviewed':'2026-11-06','validation':manifest['validation'],'restore_signature':manifest['restore_signature'],
              'game_package_checks':{'input_modes':len(modes['checks']),'player_appearance':len(regression['checks']),'passed':True,'reports':['Docs/InputModes/runtime-verification.json','Docs/InputModes/character-regression.json']}})
path.write_text(json.dumps(audit,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
print('INPUT_MODE_DOCUMENTATION_UPDATED',len(modes['checks']),len(regression['checks']))
