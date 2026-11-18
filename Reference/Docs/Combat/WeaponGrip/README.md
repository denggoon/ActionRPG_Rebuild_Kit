# 가드·킥의 대검 양손 그립 보정

확인일: 2026-10-29.

## 원인

PC 골격에는 LeftHand·RightHand는 있지만 손가락 뼈가 없다. 원본 대검 모션의 손가락을 접는 회전을 그대로 리타게팅할 수 없었다. 기존 무기 배치도 손목에서 팔뚝 방향으로 5cm 이동한 지점을 손바닥으로 추정하고 두 점 사이로 검을 놓아, 실제 손의 길이·쥐는 방향과 맞지 않았다.

Fab 플러그인 문제와는 별개다. Fab은 스토어 에셋의 탐색·다운로드·가져오기를 돕는 에디터 전용 플러그인이다. 프로젝트의 가드·카메라·TOD 코드가 Fab을 호출하지는 않는다.

## 구현 흐름

1. WeaponGripEditorLibrary가 PC의 실제 손 정점과 Hand 스킨 웨이트를 읽는다. 기본 정점·웨이트는 바꾸지 않고 MeshDescription에 GuardHandGrip 모프 델타를 별도 속성으로 저장한다.
2. 손의 손끝 부분을 손잡이 주변으로 접고 엄지를 모으는 변형을 만든다. 손목·팔은 모프 범위에서 제외하고 손 웨이트로 경계를 부드럽게 만든다. 메시의 UV·토폴로지·기본 골격과 팔 길이는 유지한다.
3. 모프의 낮은 LOD에도 적용하도록 리매핑하고, 원본·젤다·마비노기 모바일·트오세 PC 재질 부모에 MorphTargets 사용 플래그를 켠다. 색·채도 등의 표현값을 바꾸는 작업은 아니다.
4. CharacterLocomotionAnimInstance는 가드·킥의 활성 상태를 0.1초 동안 보간해 모프와 IK의 동일한 강도로 전달한다. 가드 해제 뒤에는 0으로 돌아가 기존 손 모양과 일반 공격의 무기 배치를 사용한다.
5. 오른손의 실제 손바닥 로컬 기준과 손잡이 축으로 검을 배치한다. 오른손은 손잡이 z=-5cm, 왼손은 그보다 11cm 아래를 목표로 한다. 값은 WeaponGripCalibration에 모았다.
6. 기존 컴포넌트 공간 의상 처리 노드가 왼팔 Two Bone IK를 적용한다. 팔 길이를 늘리지 않고 손 위치와 회전을 손잡이에 맞춘 다음 의상·헤어 보정을 진행한다. 이 단계에서는 게임 객체에 접근하지 않고 전달된 포즈와 기준값만 사용한다.

## 사용 기술과 이유

- MeshDescription·SkeletalMeshAttributes·Morph Target: 손가락 뼈를 새로 만들거나 평상시 손을 영구적으로 바꾸지 않고 쥐는 자세를 추가한다. 렌더 버퍼에만 델타를 넣으면 재빌드에서 사라질 수 있으므로 원본 메시 설명의 모프 속성에 저장했다.
- AnimationCore Two Bone IK: 왼팔의 관절 위치·회전을 계산하고 팔 길이는 고정한다. 손목 위치를 단순 이동시켜 팔이 늘어나는 방식은 쓰지 않는다.
- 컴포넌트 공간 애니메이션 노드: 최종 가드·킥 포즈를 입력으로 보정하므로 전진·후진·횡이동과 전신 킥에도 같은 손잡이를 기준으로 삼을 수 있다.
- MaterialUsage MorphTargets: 새 모프가 들어간 PC가 기존 재질을 그대로 사용할 수 있는 셰이더 조합을 쿠킹한다. 이 플래그가 없으면 실행 중 기본 재질로 대체될 수 있다.

## 보존·제한

assets.json의 기본 손 정점·웨이트 비교는 보정 전후가 같음을 확인한다. 바뀌는 것은 가드·킥에서만 켜는 별도 모프와 왼팔의 애니메이션 자세다. 손가락별 독립 골격이나 범용 소품 잡기 시스템을 새로 만든 것은 아니다. 현재 PC 손 형상과 대검에 맞춘 보정이다. 다른 캐릭터·무기는 손 기준과 손잡이 간격을 다시 맞춰야 한다.

## 코드 읽는 순서와 검증

WeaponGripCalibration.h → WeaponGripEditorLibrary.cpp → prepare_weapon_grip.py → CharacterLocomotionAnimInstance.cpp → AnimNode_GarmentHinge.cpp → WeaponPresentationComponent.cpp 순서로 읽는다.

기본 손 정점·웨이트는 생성 전후 동일하며 비교 해시는 assets.json에 있다. Verification/results.json은 가드·전진·횡이동·킥·사이드 킥에서 좌우 손잡이 접촉, 모프 활성/복원, 기존 가드 전투·방향 조합을 검사한다. 같은 위치의 grip 항목은 메시 배율 적용 전 cm 기준 오차다. Verification의 PNG는 실제 쿠킹된 게임의 화면이다.

문제가 생기면 GuardHandGrip 모프 존재 → NativeUpdateAnimation의 guardGripAlpha → 노드의 weaponGripAlpha 연결 → 손바닥 기준과 무기 축 → 왼팔 IK 범위 → 재질의 MorphTargets 사용 플래그 순서로 확인한다. 무기 자체를 크게 하거나 팔·손목 길이를 늘려 가리지 않는다.
