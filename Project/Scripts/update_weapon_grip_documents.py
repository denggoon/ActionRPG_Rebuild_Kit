from pathlib import Path
import json
root=Path('.')
p=root/'Docs/Updates/README.md';s=p.read_text(encoding='utf-8');s+='''

## 개선 — 2026.10.29 가드·킥 대검 양손 그립

- 손목 추정 위치 대신 오른손의 손바닥 기준으로 대검을 배치하고, 왼손을 손잡이에 맞추는 IK를 추가했습니다. 팔 길이는 늘리지 않습니다.
- 손가락 뼈가 없는 PC에 가드·킥 전용 쥐는 손 모프를 추가했습니다. 기본 손 정점·웨이트는 보존하고 가드를 해제하면 원래 손 모양으로 돌아옵니다.
- 먼 거리용 LOD와 네 PC 표현 방식의 재질에도 모프를 적용했습니다. 기존 카메라 기준 이동·빠른 킥·방어 판정은 유지합니다.
''';p.write_text(s,encoding='utf-8')
p=root/'Docs/IMPLEMENTATION_PROMPTS.md';s=p.read_text(encoding='utf-8');s+='''

## 2026-10-29 대검이 손에 맞지 않는 문제 보정

- 첨부 화면에서 대검 손잡이와 손바닥이 어긋나고 손이 제대로 쥐지 못하는 문제를 수정한다.
- 기본 PC 형태를 보존하면서 가드·킥에서 자연스럽게 손잡이를 잡도록 무기 정렬과 손 자세를 함께 확인한다.
''';p.write_text(s,encoding='utf-8')
p=root/'Docs/Combat/GUARD.md';s=p.read_text(encoding='utf-8');s+='''

## 2026-10-29 양손 그립 보정

PC에는 손가락 뼈가 없어 원본의 쥐는 손 회전이 전달되지 않았다. 평상시 기본 손 정점·웨이트를 유지한 별도 GuardHandGrip 모프를 만들고 가드·킥에만 켠다. 오른손 손바닥 기준으로 검을 고정하고 왼팔은 길이를 늘리지 않는 Two Bone IK로 맞춘다. 상세 원인·모듈·제작 과정은 [대검 양손 그립](WeaponGrip/README.md), 최종 30fps 패키지 검사 90개는 [검증 결과](WeaponGrip/Verification/results.json)를 참고한다.
''';p.write_text(s,encoding='utf-8')
p=root/'Docs/Explanations/content.json';data=json.loads(p.read_text(encoding='utf-8'));data['updated']='2026-10-29'
a={'id':'weapon-hand-grip','title':'대검 양손 그립과 쥐는 손 모프','summary':'손가락 뼈가 없는 PC가 가드·킥에서 대검을 잡도록 손 모프·오른손 기준 무기 배치·왼팔 IK를 함께 적용한다.','goal':'손바닥 밖에 손잡이가 떠 있거나 손이 펼쳐진 상태를 바로잡되 기본 손·팔 길이와 기존 일반 공격을 유지한다.','status':'구현됨','reviewed':'2026-10-29',
'steps':[{'title':'골격과 실제 손 정점 확인','detail':'PC는 LeftHand·RightHand만 있고 손가락 뼈가 없다. 원본 Mixamo 손가락 회전은 적용할 대상이 없으며, 기존 팔뚝 방향 5cm 추정도 실제 손바닥과 달랐다. 참조 자세에서 손 로컬 정점과 스킨 웨이트를 읽어 보정 범위를 정했다.'},{'title':'기본 손을 바꾸지 않는 모프 저장','detail':'WeaponGripEditorLibrary는 손끝과 엄지를 접는 델타를 별도로 만든다. MeshDescription의 모프 속성에 저장해야 재빌드와 쿠킹에서 유지된다. 기본 정점·웨이트는 읽기만 하며 생성 전후 바이트 비교와 해시를 기록했다. 낮은 LOD에는 모프를 리매핑한다.'},{'title':'오른손 기준 무기와 왼손 목표','detail':'WeaponGripCalibration의 실제 손바닥 기준을 오른손 변환으로 월드에 옮긴다. 검 손잡이 z=-5cm가 오른손 중앙에 오고, 왼손 목표는 11cm 아래다. 왼손 위치로 검을 역으로 돌리지 않으므로 무기 축이 흔들리지 않는다.'},{'title':'포즈 합성 뒤 팔 길이를 보존하는 IK','detail':'최종 가드·킥 포즈가 들어오는 컴포넌트 공간에서 왼팔 Two Bone IK로 손목 위치와 손 회전을 맞춘다. 스트레칭은 꺼 두고 이후 의상·헤어 보정을 진행한다. 가드·킥 상태에서 모프와 IK를 같은 0.1초 강도로 보간하고 해제 후 원복한다.'},{'title':'기존 재질 유지와 실행 확인','detail':'원본과 세 스타일의 PC 부모 재질에 MorphTargets 셰이더 사용 플래그를 저장한다. 색감 매개변수는 바꾸지 않는다. 최종 30fps 패키지의 90개 검사는 5가지 포즈의 양손 접촉과 모프·복원, 기존 방어·킥·방향 입력을 확인했고 모프 재질 대체 경고가 없는지도 검사했다.'}],
'modules':[{'file':f,'role':r} for f,r in [('Source/MMO/WeaponGripCalibration.h','손바닥 로컬 기준·손잡이 높이·양손 간격'),('Source/MMOEditor/WeaponGripEditorLibrary.cpp','손 정점 읽기·별도 모프 속성 저장·그래프 연결'),('Source/MMO/CharacterLocomotionAnimInstance.cpp','가드·킥 상태의 모프·IK 강도와 해제 복원'),('Source/MMO/AnimNode_GarmentHinge.cpp','컴포넌트 공간 왼팔 IK와 이후 의상 보정'),('Source/MMO/WeaponPresentationComponent.cpp','오른손 기준 무기 배치와 일반 공격 배치 보존'),('Scripts/enable_weapon_grip_materials.py','네 표현 방식의 모프 재질 셰이더 준비')]],
'stack':[{'name':n,'role':r} for n,r in [('MeshDescription·SkeletalMeshAttributes·Morph Target','기본 위치·웨이트와 분리된 쥐는 자세를 저장한다.'),('AnimationCore Two Bone IK','팔 길이를 유지한 채 왼손을 검 손잡이에 맞춘다.'),('애니메이션 컴포넌트 공간·보간','가드와 전신 킥 출력에 같은 기준을 적용하고 부드럽게 원복한다.'),('MaterialUsage MorphTargets·LOD 리매핑','기존 재질과 먼 거리 단계에서도 모프를 사용할 수 있게 한다.'),('쿠킹 패키지·본 위치 검사·실제 화면','에디터 미리보기의 결과와 최종 게임의 결과를 구분해 확인한다.')]],
'example':'손잡이의 오른손 목표는 모델 z=-5cm, 왼손은 -16cm다. 월드에서는 메시 배율을 적용한다. 가드 유지·전진·횡이동·킥·사이드 킥의 검사 지점에서 두 손 중심과 손잡이 목표의 오차는 기록 정밀도 0.001cm에서 0으로 나왔다. 이는 모든 포즈와 프레임의 피부 접촉까지 완벽함을 보장하는 값이 아니므로 실제 화면도 함께 확인한다.',
'cautions':['손가락별 독립 골격이나 범용 소품 잡기 기능이 아니다. 현재 PC 손 형상과 대검을 위한 모프·보정이다.','기본 손 정점·웨이트는 보존하지만 별도 모프와 LOD 데이터·재질 사용 플래그는 에셋에 추가된다.','IK의 팔 스트레칭은 꺼져 있다. 다른 무기의 손잡이 간격과 다른 캐릭터 체격은 따로 보정해야 한다.','재질에 MorphTargets 사용 플래그가 없으면 기본 재질로 대체될 수 있다. 그래프 수치와 별개로 플래그를 저장하고 쿠킹해야 한다.'],
'debug':['PC 메시에서 GuardHandGrip 모프가 유효한지 확인한다.','NativeUpdateAnimation의 guardGripAlpha와 의상 노드의 weaponGripAlpha 핀이 연결돼 있는지 본다.','오른손 손바닥 기준·검의 축·왼손 목표 간격 순으로 오차를 좁힌다.','팔 길이 제한 때문에 손이 닿지 않는지 확인하고 길이 확대 대신 목표와 모션을 조정한다.','런타임 로그에 missing usage flag MorphTargets가 없는지 확인한다.'],
'checks':['Docs/Combat/WeaponGrip/assets.json','Docs/Combat/WeaponGrip/Verification/results.json','Docs/Combat/WeaponGrip/Verification/execution.json','Scripts/verify_guard_package.ps1'],
'references':['Docs/Combat/WeaponGrip/README.md','Scripts/prepare_weapon_grip.py','Docs/Combat/WeaponGrip/materials.json','Source/MMO/GuardVerificationComponent.cpp'],
'history':[{'date':'2026-10-29','change':'기본 손 보존 모프·오른손 기준 배치·왼팔 IK·LOD·재질 플래그를 적용하고 30fps 패키지의 90개 검사와 5장 실제 화면으로 확인했다.'}]}
data['articles']=[x for x in data['articles'] if x['id']!=a['id']]+[a]
existing=next(x for x in data['articles'] if x['id']=='directional-guard');existing['history'].append({'date':'2026-10-29','change':'대검 손잡이 문제를 손 모프와 왼팔 IK로 보정했다. 상세 제작·검증은 별도 양손 그립 항목에 기록했다.'})
p.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
