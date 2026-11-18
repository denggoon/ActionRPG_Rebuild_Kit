"""새 패키지의 재질 검사와 화면이 준비된 뒤 수정 기록을 누적한다."""
import json,hashlib
from pathlib import Path
root=Path(__file__).resolve().parents[1]
build_log=root/'Saved/Logs/NpcMaterialWindowsPackage.log'
verification_path=root/'Docs/Porting/MainSet14/Verification/AmbientNpcsVerification.json'
assert 'BUILD SUCCESSFUL' in build_log.read_text(encoding='utf-8',errors='replace')
assert verification_path.stat().st_mtime>build_log.stat().st_mtime,'최신 빌드 이후의 실행 검사가 필요함'
report=json.loads(verification_path.read_text(encoding='utf-8-sig'))
assert report['passed'] and report['npcs']==12 and report['checks']>=152
for name in ['mesh-deformation.json','child-arm-volume.json','source-geometry.json','pose-constraints.json']:
    assert json.loads((root/'Docs/Characters/NPCAnimation'/name).read_text(encoding='utf-8'))['passed'],name
roles=['Blacksmith','Guard','Market','Innkeeper','Child']
for role in roles:
    image=root/'Docs/Characters/NPCAnimation/PackageCaptures'/(role+'.png')
    assert image.is_file() and image.stat().st_size>10000,role
    assert image.stat().st_mtime>build_log.stat().st_mtime,role
log=(root/'Saved/Logs/MainSet14-AmbientNpcs.log').read_text(encoding='utf-8',errors='replace')
assert 'missing usage flag' not in log and 'Material with missing usage flag' not in log
notes=root/'Docs/Updates/README.md';text=notes.read_text(encoding='utf-8')
heading='## 추가 — 2026.10.17 NPC 재질 및 팔 모션 수정'
if heading not in text:
    text+='\n'+heading+'\n\n- Windows 패키지에서 주민 NPC가 회색으로 표시되던 문제를 수정. 성인 4종과 어린이의 원래 텍스처·재질이 표시되도록 복구.\n- 어린이의 앉기 모션에서 손바닥 회전이 위팔까지 과도하게 전달되어 위팔이 꺼지던 현상을 완화.\n- 성인 NPC의 팔 비틀림을 줄이고 대기 시 팔 각도를 조정. 원본 메시의 크기·두께와 치마 길이, 기존 의자 배치를 유지.\n'
    notes.write_text(text,encoding='utf-8')
path=root/'Docs/Porting/MainSet14/build-status.json';status=json.loads(path.read_text(encoding='utf-8-sig'))
status.update({'package_log':'NpcMaterialWindowsPackage.log','ambient_npc_checks':report['checks'],'npc_packaged_materials_verified':True,'npc_packaged_capture_roles':roles,'map_sha256':hashlib.sha256((root/'Content/Levels/MainSet14_MMO.umap').read_bytes()).hexdigest().upper(),'verified_date':'2026-10-17'})
path.write_text(json.dumps(status,ensure_ascii=False,indent=2),encoding='utf-8')
path=root/'Docs/Characters/NPCAnimation/verification.json';all_reports=json.loads(path.read_text(encoding='utf-8'));all_reports['AmbientNpcs']=report
path.write_text(json.dumps(all_reports,ensure_ascii=False,indent=2),encoding='utf-8')
path=root/'Docs/Characters/NPCAnimation/README.md';text=path.read_text(encoding='utf-8')
text+='\n## 패키지 재질 누락 및 어린이 어깨 수정\n\n- 초기 화면 검사는 에디터 PIE였으며, 초기 패키지 동작 검사는 재질 사용 설정 누락 경고를 실패로 처리하지 않아 회색 대체 재질을 놓쳤다.\n- 정적 메시에서 이어받은 5종의 재질은 공통 M_MeshyPBR을 부모로 사용한다. 부모의 골격 메시 사용 설정을 명시적으로 저장하고 별도 프로세스에서 다시 로드해 저장 여부를 확인했다.\n- 새 패키지는 주민 12명의 재질 슬롯·기본 재질 대체 여부·골격 메시 지원·완전한 셰이더·텍스처 포함 여부까지 검사한다. 총 '+str(report['checks'])+'개 검사 통과.\n- PackageCaptures의 Blacksmith, Guard, Market, Innkeeper, Child.png는 실제 Windows 패키지에서 촬영했다.\n- 어린이의 위팔 관절 시작점이 소매 중간에 있어 어깨를 돌릴 때 소매가 길게 처졌다. 관절 시작점을 실제 어깨로 옮기고 앉기 모션을 다시 계산했다. 공간 거리만으로 가중치를 재분배한 후보는 피부가 늘어나 폐기했다. 최종본은 기존 가중치와 정점 위치·면·UV를 유지한다.\n- NPC 에셋 생성 시에도 골격 메시 재질 사용 설정을 저장한다.\n'
text+='\n### 재생 중 팔 변형 원인과 최종 조정\n\n- 위팔 꺼짐의 직접 원인은 손바닥 지지 방향을 맞추는 큰 회전을 위팔까지 강제한 것이었다. 몸통과 위팔의 회전이 섞이는 정점이 안으로 눌렸다. 어깨 위치 수정만으로는 해결되지 않았다.\n- 최종 앉기 모션은 손바닥 회전을 위팔·팔뚝에 절반만 전달하고 손의 지지 방향은 유지한다. 위팔 영향 정점 42,611개의 전체 51프레임 최소 축 비율은 약 0.919, 최소 단면 비율은 약 0.844다. 이 수치는 혼합 회전의 수축 검사이며 실제 팔 전체 둘레 측정값은 아니다.\n- 성인은 기존 어깨 움직임을 유지하고 팔 축 비틀림을 줄이며 Idle의 위팔을 약 10도 벌린다. 원본 메시의 두께·크기는 변경하지 않았다.\n'
path.write_text(text,encoding='utf-8')
print('NPC_PACKAGED_MATERIAL_DELIVERY_RECORDS_OK')


