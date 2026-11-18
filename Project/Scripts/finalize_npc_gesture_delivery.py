"""실제 패키지 검사가 끝난 뒤 동작 수정 기록을 누적한다."""
import json,hashlib
from pathlib import Path
root=Path(__file__).resolve().parents[1]
folder=root/'Docs/Characters/NPCAnimation'
build=root/'Saved/Logs/NpcGestureWindowsPackage.log'
verification=root/'Docs/Porting/MainSet14/Verification/AmbientNpcsVerification.json'
assert 'BUILD SUCCESSFUL' in build.read_text(encoding='utf-8',errors='replace')
assert verification.stat().st_mtime>build.stat().st_mtime
report=json.loads(verification.read_text(encoding='utf-8-sig'))
assert report['passed'] and report['checks']>=196
for name in ['gesture-refinement-verification','pose-constraints','mesh-deformation','source-geometry','child-arm-volume']:
    assert json.loads((folder/(name+'.json')).read_text(encoding='utf-8'))['passed'],name
heading='## 추가 — 2026.10.17 NPC 앉기 및 인사 동작 개선'
notes=root/'Docs/Updates/README.md';text=notes.read_text(encoding='utf-8')
if heading not in text:
    text+='\n'+heading+'\n\n- 어린이의 발목만 움직이던 앉기 동작을 수정. 원본 Sitting의 좌우 리듬을 유지하면서 무릎을 축으로 종아리와 발이 함께 흔들리도록 변경.\n- 고개 인사를 정면에서 가볍게 끄덕이고 정면으로 돌아오는 동작으로 조정. 과도하게 몸을 숙이던 자세를 보정.\n- 손 흔들기 속도를 낮추고 동작을 끝까지 재생한 뒤 부드럽게 대기로 돌아오도록 조정.\n- 원본 메시의 크기·두께와 치마 길이, 기존 의자 배치를 유지.\n'
    notes.write_text(text,encoding='utf-8')
path=root/'Docs/Porting/MainSet14/build-status.json';status=json.loads(path.read_text(encoding='utf-8-sig'))
status.update({'package_log':build.name,'ambient_npc_checks':report['checks'],'npc_gesture_refinement_verified':True,'verified_date':'2026-10-17','map_sha256':hashlib.sha256((root/'Content/Levels/MainSet14_MMO.umap').read_bytes()).hexdigest().upper()})
path.write_text(json.dumps(status,ensure_ascii=False,indent=2),encoding='utf-8')
path=folder/'verification.json';all_reports=json.loads(path.read_text(encoding='utf-8'));all_reports['AmbientNpcs']=report;all_reports['GestureRefinement']=json.loads((folder/'gesture-refinement-verification.json').read_text(encoding='utf-8'))
path.write_text(json.dumps(all_reports,ensure_ascii=False,indent=2),encoding='utf-8')
path=folder/'README.md';text=path.read_text(encoding='utf-8');heading='## 2026-10-17 앉기와 인사 동작 재조정'
if heading not in text:
    text+='\n'+heading+'\n\n- 기존 Sitting은 종아리 방향이 작은 임의 사인파로 대체되어 원본 무릎 차기가 사라졌다. 원본 종아리 각도의 좌우 위상과 곡선을 가져오고 진폭만 줄여 약 -14~30도로 조정했다. 발의 방향도 같은 무릎 회전을 따라가며 발목 상대 각도는 유지한다. 허벅지 각도와 의자 배치는 유지한다.\n- Acknowledging은 원본 첫 프레임을 정면 기준으로 삼아 약 10.85도의 끄덕임만 적용한다. 몸통은 기준 방향을 유지하고, 목은 끄덕임의 35%, 머리는 전체 각도로 보정한다.\n- Waving 원본 길이는 약 0.533초다. 몽타주 RateScale 0.35로 동작 시간을 약 1.524초로 늘렸다. 블렌드 인 0.25초, 블렌드 아웃 0.6초, BlendOutTriggerTime 0으로 마지막 동작을 생략하지 않는다. Acknowledging은 원래 속도를 유지하고 0.5초에 걸쳐 대기로 복귀한다.\n- gesture-refinement-verification.json은 무릎 축·종아리 각도 범위·발목 상대 회전·고개 및 몸통 각도를 검사한다. 전체 13개 모션의 변형 검사, 원본 메시 비교, 팔의 수축 검사를 다시 통과했다. 실제 패키지 주민 검사 '+str(report['checks'])+'개 통과.\n- GesturePreview의 GIF는 보정한 모션의 Blender 측면 렌더이며, PackageCaptures는 실제 패키지의 정지 화면이다.\n'
    path.write_text(text,encoding='utf-8')
print('NPC_GESTURE_DELIVERY_RECORDS_OK')
