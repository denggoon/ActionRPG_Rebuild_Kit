"""손 인사의 자세와 실제 패키지 촬영 결과를 확인한 뒤 기록을 누적한다."""
import json
from pathlib import Path
root=Path(__file__).resolve().parents[1];folder=root/'Docs/Characters/NPCAnimation'
build=root/'Saved/Logs/NpcWaveWindowsPackage.log';path=root/'Docs/Porting/MainSet14/Verification/AmbientNpcsVerification.json'
assert 'BUILD SUCCESSFUL' in build.read_text(encoding='utf-8',errors='replace')
assert path.stat().st_mtime>build.stat().st_mtime
report=json.loads(path.read_text(encoding='utf-8-sig'));assert report['passed'] and report['checks']>=196
for name in ['wave-pose-verification','pose-constraints','mesh-deformation','source-geometry','child-arm-volume']:
    assert json.loads((folder/(name+'.json')).read_text(encoding='utf-8'))['passed'],name
for role in ['Blacksmith','Guard','Market','Innkeeper']:
    capture=folder/'PackageWaveCaptures'/(role+'.png')
    assert capture.is_file() and capture.stat().st_mtime>build.stat().st_mtime,role
notes=root/'Docs/Updates/README.md';text=notes.read_text(encoding='utf-8');heading='## 추가 — 2026.10.17 NPC 손 인사 자세 개선'
if heading not in text:
    text+='\n'+heading+'\n\n- 성인 주민 4종의 손 인사에서 손이 낮고 팔과 손목이 꼬이던 자세를 개선. 얼굴 옆으로 손을 들고 팔뚝을 세워 손바닥이 상대를 향하도록 조정.\n- 체형마다 다른 팔 길이에 맞춰 팔꿈치 위치를 조정하고 손목이 과도하게 꺾이지 않도록 보정.\n- 원본 메시의 크기·두께와 기존 대기·앉기·고개 인사, 손 인사 재생 속도·복귀 시간을 유지.\n'
    notes.write_text(text,encoding='utf-8')
path=root/'Docs/Porting/MainSet14/build-status.json';status=json.loads(path.read_text(encoding='utf-8-sig'));status.update({'package_log':build.name,'ambient_npc_checks':report['checks'],'npc_wave_pose_verified':True,'verified_date':'2026-10-17'})
path.write_text(json.dumps(status,ensure_ascii=False,indent=2),encoding='utf-8')
path=folder/'verification.json';all_reports=json.loads(path.read_text(encoding='utf-8'));all_reports['AmbientNpcs']=report;all_reports['WavePose']=json.loads((folder/'wave-pose-verification.json').read_text(encoding='utf-8'))
path.write_text(json.dumps(all_reports,ensure_ascii=False,indent=2),encoding='utf-8')
path=folder/'README.md';text=path.read_text(encoding='utf-8');heading='## 2026-10-17 Waving 손 높이와 비틀림 개선'
if heading not in text:
    text+='\n'+heading+'\n\n- 이전 방식은 원본의 팔 방향만 복사하고 손목을 고정했다. NPC마다 다른 위팔·팔뚝 비율 때문에 손이 낮았고 손바닥 방향도 맞지 않았다.\n- 얼굴과 손의 상대 높이를 원본에서 가져온다. 팔뚝을 세우고 관절 길이를 유지하면서 팔꿈치의 옆 위치를 체형에 맞춘다. 손 메시에서 측정한 손가락·손등 방향으로 회전을 맞추고 손목 회전은 기준 자세 대비 35도 이내로 제한한다.\n- wave-pose-verification.json에 4종 각각 65개 시점의 손 높이, 손바닥·손가락 방향, 손목 각도, 팔 길이 오차를 기록했다. 전체 13개 모션의 변형·원본 메시 보존 검사도 다시 확인했다.\n- PackageWaveCaptures는 실제 Windows 패키지에서 Waving 재생 중 촬영했다. 단순 Idle 화면이나 골격 호환 검사만으로 자세가 자연스럽다고 판단하지 않는다.\n- Sitting, Acknowledging, 대기 자세, 캐릭터 메시와 가중치, 배치를 변경하지 않았다. 손 인사의 기존 0.35배 재생 속도와 0.6초 복귀 설정도 유지한다.\n'
    path.write_text(text,encoding='utf-8')
print('NPC_WAVE_DELIVERY_RECORDS_OK')

