"""패키지 실행 검사가 통과한 경우에만 업데이트 기록을 누적한다."""
import hashlib,json
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read_report(path):
    raw=path.read_bytes()
    return json.loads(raw.decode('utf-16' if raw.startswith((b'\xff\xfe',b'\xfe\xff')) else 'utf-8-sig'))
assert 'BUILD SUCCESSFUL' in (root/'Saved/Logs/NpcAmbientWindowsPackage.log').read_text(encoding='utf-8',errors='replace')
reports={}
for name in ['mesh-deformation','source-geometry','pose-constraints','child-arm-volume']:
    report=json.loads((root/'Docs/Characters/NPCAnimation'/(name+'.json')).read_text(encoding='utf-8'))
    assert report['passed'],name
    reports[name]=report
for name in ['AmbientNpcs','IdleReturn','Training','Dodge']:
    report=json.loads((root/'Docs/Porting/MainSet14/Verification'/f'{name}Verification.json').read_text(encoding='utf-8-sig'))
    assert report['passed'],name
    reports[name]=report
assert reports['AmbientNpcs']['npcs']==12
assert reports['IdleReturn']['motions']==6 and reports['IdleReturn']['checks']>=54
for name in ['CharacterScale','CameraSettings','CameraPreset']:
    report=read_report(root/'Docs/Characters/Scale'/f'npc-final-{name}Verification.json')
    assert report['passed'],name
    reports[name]=report
notes=root/'Docs/Updates/README.md'
text=notes.read_text(encoding='utf-8')
heading='## 추가 — 2026.10.16 주민 대기·인사와 팔 스트레칭'
if heading not in text:
    text+='\n'+heading+'\n\n'
    text+='- 배치된 주민 12명에게 성별에 맞는 기본 대기 애니메이션 적용. 어깨 관절과 팔 방향을 맞춰 편하게 팔을 내린 자세로 조정.\n'
    text+='- 성인 주민에게 가까이 가면 손 흔들기 또는 인사를 한 번 재생하고 기본 대기로 복귀. 멀어졌다 다시 접근하면 재인사.\n'
    text+='- 어린이는 기존 의자 가장자리에 걸터앉아 대기하도록 변경. 치마 원래 길이를 유지하며 상체를 세우고 허벅지·발 차올림 각도를 낮춤. 원래 배치된 쪽을 향해 앉고 양손은 의자 위에 놓음.\n'
    text+='- 인사 중 과하게 꺾이는 손목과 어린이 팔의 비틀림을 보정.\n'
    text+='- 어린이를 포함한 모든 주민이 기본 대기에서 고개를 숙이지 않고 정면을 바라보도록 조정.\n'
    text+='- 서윤이 지상에서 멈춰 있을 때 숫자 6으로 팔 스트레칭 재생. 장기 대기의 무작위 동작에도 추가.\n'
    text+='- 기존 숫자 1~5의 동작과 이동·공격 등에 의한 취소, 발 접지와 자연스러운 대기 복귀 유지.\n'
    notes.write_text(text,encoding='utf-8')
status_path=root/'Docs/Porting/MainSet14/build-status.json'
status=json.loads(status_path.read_text(encoding='utf-8-sig'))
status.update({'package_log':'NpcAmbientWindowsPackage.log','map_sha256':hashlib.sha256((root/'Content/Levels/MainSet14_MMO.umap').read_bytes()).hexdigest().upper(),'npc_count':12,'ambient_npc_checks':reports['AmbientNpcs']['checks'],'planted_idle_checks':reports['IdleReturn']['checks'],'idle_variation_count':6,'seated_upright_original_skirt_verified':True,'verified_date':'2026-10-16','current_package_checks':['Training','Dodge','IdleReturn','AmbientNpcs','CharacterScale','CameraSettings','CameraPreset']})
status_path.write_text(json.dumps(status,ensure_ascii=False,indent=2),encoding='utf-8')
output=root/'Docs/Characters/NPCAnimation/verification.json'
output.write_text(json.dumps(reports,ensure_ascii=False,indent=2),encoding='utf-8')
readme=root/'Docs/Characters/NPCAnimation/README.md'
text=readme.read_text(encoding='utf-8')
if '## 최종 검사 결과' not in text:
    text+='\n## 최종 검사 결과\n\n'
    text+=f"- Windows 패키지 빌드와 실행 검사 통과. 주민 {reports['AmbientNpcs']['npcs']}명에 대한 {reports['AmbientNpcs']['checks']}개 검사 통과.\n"
    text+=f"- 서윤의 대기 {reports['IdleReturn']['motions']}종에 대한 {reports['IdleReturn']['checks']}개 입력·재생·취소·복귀·발 접지 검사 통과.\n"
    text+='- 기존 훈련 전투·회피와 캐릭터 크기·이동·점프·카메라 설정 검사 통과.\n'
    text+='- 실제 게임 재질의 어린이 정면·측면에서 의자 가장자리 배치·곧은 상체·낮춘 허벅지와 원래 길이의 치마 확인.\n'
    text+='- 검사 원본은 `verification.json`, 화면은 `Captures/Child-idle-front.png`와 `Captures/Child-idle-side.png`에 보관.\n'
    readme.write_text(text,encoding='utf-8')
print('AMBIENT_NPC_DELIVERY_RECORDS_OK')
