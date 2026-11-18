"""새 패키지의 실행 검사가 끝난 뒤 Idle 자세 보정 기록을 추가한다."""
import json,shutil
from pathlib import Path

root=Path(__file__).resolve().parents[2]
package=root/'Saved/WithPlayerPackage/Windows/MMO'
result=package/'Saved/PlayerAppearanceVerification.json'
assert result.stat().st_mtime>(package/'Content/Paks/MMO-Windows.utoc').stat().st_mtime,'새 패키지 실행 검사가 필요하다.'
raw=result.read_bytes()
validation=json.loads(raw.decode('utf-16' if raw.startswith(b'\xff\xfe') else 'utf-8-sig'))
assert validation['passed'] and len(validation['checks'])==104
validation['conditions']={'fps_limit':60,'side_view':True,'offscreen':True}
validation['previous_run']={'result':'DXGI_ERROR_DEVICE_HUNG','resource':'SkinCacheTangents','log':'Saved/Logs/WithIdleRuntime_GPUFailure.log','note':'프레임 제한 없는 검수에서 GPU 종료가 한 번 발생했다. 60fps 재실행은 통과했으며 이 원인이나 해결 여부를 Idle 보정으로 단정하지 않는다.'}
folder=root/'Docs/Characters/With'
(folder/'idle-posture-runtime-verification.json').write_text(json.dumps(validation,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
images=folder/'Preview/IdlePosture';images.mkdir(parents=True,exist_ok=True)
for image in (package/'Saved/PlayerAppearanceVerification').glob('*.png'):
    shutil.copy2(image,images/image.name)

def append_once(path,heading,body):
    if heading not in path.read_text(encoding='utf-8-sig'):
        with path.open('a',encoding='utf-8') as stream:
            stream.write('\n\n'+heading+'\n\n'+body+'\n')

append_once(folder/'README.md','## 2026-11-06 Idle 자세 보정',
'''위드 네 체형의 대기 자세에서 평균 약 26도 앞으로 기울던 목을 세우고, 평균 약 13도 아래를 향하던 시선을 수평 부근으로 보정했다. 머리만 들어 올리지 않고 상부 척추·목·머리의 회전을 나눠 조절한다. 기존 호흡과 작은 시선 변화, 8.2667초 길이, 골반·발 위치는 유지한다.

각 체형 497프레임을 확인했다. 보정 후 시선 평균은 약 +1도이고 목의 기울기 범위는 약 -2~+1.8도다. 보정 대상은 위드의 Idle 클립뿐이며 걷기·공격·가드와 서윤 모션에는 공통 보정값을 추가하지 않았다. 보정은 에셋에 저장하므로 실행 중 별도 보정 Tick이 생기지 않는다.

수치는 idle-posture-correction.json, 새 패키지의 104개 검사는 idle-posture-runtime-verification.json, 실제 옆모습은 Preview/IdlePosture에 보관한다. 리타게팅 재생성에서도 같은 보정을 호출하며 보정 전 Male 클립에서 다시 베이크해 각도가 누적되지 않는다.

패키지 검사는 60fps에서 통과했다. 그 전의 프레임 제한 없는 검수에서는 SkinCacheTangents 관련 GPU 종료가 한 번 발생해 Saved/Logs/WithIdleRuntime_GPUFailure.log에 보존했다. 이 재실행 성공을 GPU 오류 원인의 규명이나 수정 완료로 해석하지 않는다.''')

append_once(root/'Docs/Updates/README.md','## 수정 — 2026.11.06 위드 대기 자세',
'''- 위드 3.5·4·4.3·4.5등신이 대기할 때 목을 앞으로 내밀고 지면을 바라보던 자세를 수정했습니다.
- 목과 상체를 세우고 정면을 자연스럽게 바라보도록 조정했습니다. 기존 호흡 움직임과 발 접지는 유지합니다.''')
append_once(root/'Docs/IMPLEMENTATION_PROMPTS.md','## 2026-11-06 위드 Idle 거북목 보정',
'''- 요청: 위드 네 체형의 Idle에서 너무 지면을 바라보는 거북목 자세를 똑바르게 수정한다.
- 범위: 대기 클립의 상부 척추·목·머리 평균 회전을 보정하고 작은 호흡·시선 변화와 발 접지를 유지한다. 체형별 옆모습과 기존 동작 전환을 검수한다.''')
append_once(root/'Docs/RebuildKit/RESOURCE_CONTRACTS.md','## 위드 Idle 자세 보정 — 2026-11-06',
'''베이크된 Idle 에셋에는 상부 척추·목·머리의 자세 보정이 포함된다. 재생성 시 Scripts/Characters/correct_with_idle_posture.py의 correct_idle을 호출한다. main은 보정 전 Male Idle에서 먼저 재생성하므로 반복 실행해도 보정이 누적되지 않는다. 다른 모션이나 전체 골격에 회전 보정을 일괄 적용하지 않는다. 목 축·머리 정면 축은 새 모델에 맞게 다시 확인해야 한다.''')

path=root/'Docs/Explanations/content.json'
doc=json.loads(path.read_text(encoding='utf-8-sig'))
article=next(row for row in doc['articles'] if row['id']=='player-character-selection')
step={'title':'Idle의 목과 시선 보정','detail':'남성 모션을 위드에 옮긴 결과 목 축이 약 26도 앞으로 기울고 시선은 수평보다 평균 약 13도 아래를 향했다. 각 체형의 Idle 전 프레임을 먼저 읽고 상부 척추·목·머리의 평균 방향을 구한다. 목표 컴포넌트 회전에서 보정된 부모 회전을 역산해 세 본의 로컬 회전 키만 기록한다. 고정 평균 오프셋이므로 호흡과 작은 시선 변화가 남는다. 재생 시간·골반·발 위치를 비교하고 각 체형 497프레임에서 시선과 목 기울기를 검사한다. 결과는 Idle 에셋에 베이크되며 실행 중 추가 계산은 없다.'}
article['steps']=[row for row in article['steps'] if row['title']!=step['title']]+[step]
module={'file':'Scripts/Characters/correct_with_idle_posture.py','role':'Idle의 척추·목·머리 회전 보정과 전 프레임의 시선·발 접지 검사'}
article['modules']=[row for row in article['modules'] if row['file']!=module['file']]+[module]
for report in ['Docs/Characters/With/idle-posture-correction.json','Docs/Characters/With/idle-posture-runtime-verification.json']:
    if report not in article['checks']:
        article['checks'].append(report)
history={'date':'2026-11-06','change':'위드 네 체형 Idle의 거북목·지면 시선 원인과 세 본 회전 베이크, 발 접지 및 실제 패키지 검수 설명 추가'}
if history not in article['history']:
    article['history'].append(history)
article['reviewed']='2026-11-06';doc['updated']='2026-11-06'
path.write_text(json.dumps(doc,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')

manifest=json.loads((root.parent/'MMO_REBUILD_KIT/Manifest.json').read_text(encoding='utf-8-sig'))
path=root/'Docs/RebuildKit/final-verification.json'
audit=json.loads(path.read_text(encoding='utf-8-sig'))
audit.update({'reviewed':'2026-11-06','validation':manifest['validation'],'restore_signature':manifest['restore_signature'],
              'game_package_checks':{'player_appearance':104,'passed':True,'report':'Docs/Characters/With/idle-posture-runtime-verification.json'}})
path.write_text(json.dumps(audit,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
print('WITH_IDLE_DOCUMENTATION_UPDATED')
