# 여관주인 머리 색 보정

## 적용 범위

2026-10-20 사용자가 승인한 텍스처 보정 예상 시안을 기준으로 작업했다. 텍스처만 바꾸는 시도를 검토한 뒤, 앞머리와 이마에 겹치는 UV가 있음을 확인했다. 머리·피부를 구분하는 재질 마스크를 함께 사용하는 방식은 사용자에게 설명하고 별도로 승인받았다.

- 원본 BaseColor 등 6개 텍스처 참조와 기본 재질의 나머지 처리를 유지한다.
- 정점 색 R은 머리 표면, G는 이마·귀의 피부 보정 영역으로 사용한다. 구분값은 애니메이션을 따라가며 UV 겹침의 영향을 받지 않는다.
- 머리 영역의 살색 성분만 주변 머리색에 맞춰 낮춘다. 피부 영역의 짙은 색 오염은 피부색으로 복구한다.
- 여관주인 전용 재질과 인스턴스를 적용한다. 다른 주민의 재질은 수정하지 않는다.
- 정점 위치·노멀·삼각형·두 UV 채널·골격·관절 가중치는 보존한다. 원래 각진 머리 실루엣과 가닥의 모양은 유지한다.

## 원인과 제외한 후보

`inspect_innkeeper_uv_overlap.py`에서 이마와 앞머리의 서로 다른 삼각형이 같은 UV 위치를 공유하는 사례를 확인했다. 예를 들어 원본 면 164761과 184701은 다른 3차원 위치에 있으나 UV가 겹친다. 두 UV 채널 모두 겹침 사례가 있었다.

AI가 만든 예상 시안은 실제 UV 제약을 반영한 엔진 결과물이 아니다. 생성한 전체 아틀라스·부분 이미지의 직접 교체 후보는 UV 정합성과 피부 보존 문제가 있어 적용하지 않았다. 이전에 시도한 형상 평활화·UV 이동·단색 보정 후보도 사용자 요청으로 제외했다.

최종 적용은 원본 텍스처를 읽는 전용 재질의 색 보정이다. 생성 이미지를 원본 텍스처 전체에 덮어쓰지 않았다.

## 재현과 검증

1. `Scripts/prepare_innkeeper_material_mask.py`: 원본 Blender 모델에서 구분 마스크만 추가하고 실제 재질 미리보기를 만든다.
2. `Scripts/export_innkeeper_material_mask.py`: 기존 센티미터 FBX 내보내기와 같은 단위·골격 방향으로 여관주인만 내보낸다.
3. `Scripts/apply_innkeeper_material_mask.py`: 기존 골격·애니메이션을 유지하며 마스크와 전용 재질을 적용한다. 원본 에셋은 `Saved/InnkeeperMaterialBackup`에 보관한다.
4. `Scripts/export_innkeeper_mask_verification.py`, `Scripts/verify_innkeeper_material_geometry.py`: 저장된 엔진 에셋을 다시 읽어 원본 형상·UV·골격·가중치와 구분 마스크를 검사한다.
5. 패키지의 `-VerifyAmbientNpcs -CaptureAmbientNpcs -CaptureInnkeeperHair`로 대기·손 인사·고개 인사의 확대 화면과 재질·애니메이션 동작을 검사한다.

`engine-geometry-verification.json`은 엔진에서 내보낸 수정 전후 129,166개 정점의 위치·노멀·두 UV·관절·가중치 오차가 모두 0임을 기록한다. 삼각형 순서와 골격도 동일하다. 정점 색 구분값과 재질 참조만 추가했다.

`Before*.png`와 `Material*.png`는 같은 조명에서 비교한 Blender 결과다. 최종 패키지 화면과 검사는 `package-verification.json` 및 `PackageCaptures/`에 따로 기록한다.
