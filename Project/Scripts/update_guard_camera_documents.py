from pathlib import Path
import json
root=Path('.')
p=root/'Docs/Combat/GUARD.md';s=p.read_text(encoding='utf-8');s=s.replace('2026-10-28 구현.','2026-10-28 구현, 2026-10-29 카메라 기준 이동·킥 속도 개선.');s=s.replace('W/S/A/D와 조이스틱은 가드 시작 방향의 전후좌우로 이동한다. 카메라와 주목 대상이 바뀌어도 가드 방향은 유지한다.','W/S/A/D와 조이스틱은 카메라의 수평 방향을 기준으로 이동한다. 가드 시작 방향은 그대로 고정한다. 화면 아래를 보며 가드한 상태에서 W를 누르면 화면 위로 이동하며 캐릭터는 후진 하체 모션을 사용한다.');s=s.replace('CharacterMovement는 가드 방향에 이동 입력을 투영한다.','CharacterMovement는 실제 PlayerViewPoint의 수평 카메라 방향에 이동 입력을 투영한다. AnimInstance가 실제 속도를 가드 방향에 다시 투영해 전진·후진·횡이동 하체를 선택한다.');s=s.replace('CharacterMovement가 저장한 방향의 전후좌우로 실제 이동한다.','CharacterMovement가 실제 카메라의 수평 전후좌우로 이동한다.');s+='''

## 2026-10-29 카메라 기준 이동과 빠른 킥

입력의 기준과 방어의 기준을 구분했다. PlayerController.GetPlayerViewPoint의 yaw로 W/S/A/D·조이스틱 이동 벡터를 만들고, 회전 금지는 기존 GuardFacing으로 유지한다. 하체는 이 실제 월드 속도를 캐릭터 정면·오른쪽에 내적하므로, 화면 위로 움직이는 것이 현재 가드 방향에서는 뒤로 걷기일 수도 있다. 주목 중에도 가드 중의 입력은 카메라 기준이다. 가드 밖의 기존 주목 이동은 바꾸지 않았다.

킥은 기본 검 공격과 같은 구간별 속도 보간 원리를 사용한다. 준비 2.4배, 판정 2.8배, 회복 2.6배이며, 연결된 2타의 준비만 3.8배로 빠르게 재생한다. 원본 길이와 준비 자세 자체를 잘라내지 않는다. 2타 예약이 있으면 1타의 hitEnd 이후이면서 진행도 0.64에 도달할 때 연결한다. 늦은 추가 입력도 예약 구간 안이라면 받을 수 있다. 판정 크기·피해는 바꾸지 않았다.

빠른 재생에서는 한 프레임이 판정의 끝을 지날 수 있다. 이전·현재 진행도와 hitStart/hitEnd가 겹치는 구간만 선형 보간해 발 Sweep의 시작과 끝을 제한한다. 타별 중복 방지는 기존 대상 집합을 쓴다. Montage Notify는 같은 애니메이션 시간에 남아 있어 빨라진 재생을 따라 실행된다.

추가 전투 자료는 FGuardKickStage의 windupPlayRate/swingPlayRate/recoveryPlayRate/chainedWindupPlayRate/chainAt다. Scripts/tune_guard_camera_combat.py로 실제 에셋에 저장하며 [적용 자료](GuardPlan/camera-kick-timing.json)에 값이 있다.

30fps로 제한한 쿠킹 패키지에서 [검사 74개](GuardCameraKick/Verification/results.json)를 통과했다. 가드 4방향 × 카메라 2방향 × W/S/A/D·대각선 조이스틱 5가지의 40조합, 기존 방어·피해·중복 방지, 한 번 입력·유지·판정 중 추가 클릭을 검사했다. 관측값은 1타 0.610초, 유지 입력 2타 전체 1.010초, 추가 클릭으로 2타가 시작된 시점은 1타 시작 후 0.433초다. 프레임과 환경에 따른 차이가 있으며 확정 밸런스 수치는 아니다.
''';p.write_text(s,encoding='utf-8')
p=root/'Docs/Combat/GuardPlan/PLAN.md';s=p.read_text(encoding='utf-8');s=s.replace('작성일: 2026-10-28 / 상태: 구현·쿠킹 패키지 검증 완료','작성일: 2026-10-28 / 상태: 구현·쿠킹 패키지 검증 완료\n\n2026-10-29 사용자 보완 요청으로 이동 입력은 카메라 기준으로 변경했다. 방어 방향 고정은 유지한다. 킥 속도와 2타 연결도 개선했으며 현재 동작은 [구현 설명](../GUARD.md)의 2026-10-29 항목을 따른다. 아래는 최초 승인 계획의 기록이다.');p.write_text(s,encoding='utf-8')
p=root/'Docs/Updates/README.md';s=p.read_text(encoding='utf-8');s+='''

## 개선 — 2026.10.29 가드 이동 방향과 킥 연결

- 가드 중 W/S/A/D와 조이스틱이 카메라 기준으로 이동하도록 수정했습니다. 방어 방향은 계속 고정되며 실제 이동 방향에 맞는 전진·후진·횡이동 모션을 사용합니다.
- 킥의 준비·타격·회복을 빠르게 조정했습니다. 1타 판정 중 추가 공격을 입력하면 1타 판정을 마친 뒤 긴 회복을 줄이고 준비가 빠른 2타로 연결합니다.
- 빠른 재생에서도 판정 구간과 겹치는 발 궤적만 검사하도록 개선했습니다. 피해량과 타별 중복 방지는 유지합니다.
''';p.write_text(s,encoding='utf-8')
p=root/'Docs/IMPLEMENTATION_PROMPTS.md';s=p.read_text(encoding='utf-8');s+='''

## 2026-10-29 가드 이동 기준·킥 속도 보완

- 캐릭터의 가드 방향과 무관하게 W/S/A/D·조이스틱은 카메라 기준으로 움직이도록 한다. 가드 정면 고정은 유지한다.
- 가드 중 킥을 기본 공격에 가까운 빠른 템포로 조정한다. 1타 판정 중 추가 공격이 있으면 2타의 준비와 연결을 빠르게 한다.
- 판정·피해·중복 방지와 입력 해제 후 복귀를 보존하고 실제 패키지에서 방향 조합과 소요 시간을 확인한다.
''';p.write_text(s,encoding='utf-8')
p=root/'Docs/Explanations/content.json';data=json.loads(p.read_text(encoding='utf-8'));a=next(x for x in data['articles'] if x['id']=='directional-guard');data['updated']='2026-10-29';a['reviewed']='2026-10-29'
a['steps'][1]['detail']='CharacterMovement는 실제 PlayerViewPoint의 수평 yaw로 입력 이동 벡터를 만든다. 방어 정면은 저장한 GuardFacing으로 유지한다. AnimInstance는 실제 속도를 캐릭터의 정면·오른쪽에 내적해 하체를 고른다. 따라서 아래를 보며 가드하고 W를 누르면 화면 위로 이동하면서 후진 하체를 사용한다. 기존 수중 감속은 한 번만 적용한다.'
a['steps'][3]['detail']='킥은 기존 DefaultSlot의 전신 Montage로 재생한다. 준비 2.4배·판정 2.8배·회복 2.6배를 부드럽게 보간한다. 추가 입력·유지로 예약된 2타는 1타 hitEnd와 chainAt 0.64 이후에 연결하고 준비를 3.8배로 재생한다. 1타의 유효 판정을 자르지 않고 회복만 줄인다. 종료 후 입력 소비와 화면 밖 본 갱신 복구는 유지한다.'
a['steps'][4]['detail']='오른발/왼발의 이전·현재 위치 사이를 구형 Sweep으로 검사한다. 빨라진 재생에서 한 프레임이 판정 끝을 지나도, 이전·현재 진행도와 타격 구간이 겹치는 부분을 보간해 검사한다. 타별 대상 집합으로 중복 피해를 막고 Kick 출처로 검날 이벤트와 구분한다. 원래 Montage Notify가 빨라진 재생을 따라 수면 효과를 호출한다.'
a['steps'][-1]['detail']='회피·점프·UI·포커스 이탈·피격·사망에서 상태를 정리한다. 2026-10-29 쿠킹 패키지의 30fps 검사 74개는 가드 4방향·카메라 2방향·키보드/대각선 조이스틱 5가지의 40조합, 방어·발 판정·단일/유지/추가 클릭·일반 공격 복귀를 확인한다. 화면과 실행 파일 해시는 별도 기록에 있다.'
a['example']+=' 2026-10-29의 30fps 관측값은 1타 0.610초, 유지 입력 2타 1.010초, 판정 중 추가 클릭 시 2타 시작 0.433초다. 카메라가 화면 위를 정면으로 보고 캐릭터가 아래를 보며 가드할 때 W는 위로 이동하게 하고 하체에는 후진이 선택된다.'
a['checks']=['Scripts/verify_guard_package.ps1','Docs/Combat/GuardCameraKick/Verification/results.json','Docs/Combat/GuardCameraKick/Verification/execution.json'];a['references'] += ['Scripts/tune_guard_camera_combat.py','Docs/Combat/GuardPlan/camera-kick-timing.json'];a['history'].append({'date':'2026-10-29','change':'가드의 입력 이동은 카메라 기준, 하체 모션은 고정한 캐릭터 기준으로 분리했다. 킥 구간별 속도·빠른 2타 준비·회복 단축과 구간을 보존하는 발 Sweep을 구현하고 30fps 74개 검사를 통과했다.'});p.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
