// 실제 충돌체를 사용해 최소 거리와 자동 대처의 종속 관계를 검사한다.
component->Restore();
component->_fadeEnabled = 0;
component->_fadeTrigger = 0;
component->_highViewEnabled = 1;
component->_avoidEnabled = 0;
component->_minimumDistance = 220;
component->_highViewHeight = 300;
component->_highViewAngle = 75;
component->_highViewDelay = .1F;
wall->SetActorRotation(FRotator::ZeroRotator);
wall->SetActorScale3D(FVector(.3, 4, 1));
wall->SetActorLocation(focus + FVector(100, 0, 20));
auto const solve = [&](float const dt, bool const enabled = true, bool const manualInput = false)
{
	return component->ResolveCamera(focus, camera, dt, enabled, manualInput, 30, 5, 60, 16.0F/9.0F);
};
auto const firstLimited = solve(0);
record(FVector::Distance(firstLimited, focus) >= 219.9, TEXT("근접 장애물이 있어도 자동 보정 최소 거리 유지"));
auto high = firstLimited;
for (int32 frame = 0; frame < 90; ++frame)
{
	high = solve(1.0F/60);
}
record(high.Z - focus.Z > 100 && FMath::Abs((high-focus).Rotation().Yaw) < .1,
	TEXT("좌우 회피가 꺼져 있으면 높은 구도만 사용"));
record((high-focus).Rotation().Pitch <= 75.1 && high.Z - firstLimited.Z <= 300.1,
	TEXT("높은 구도의 각도·추가 높이 제한"));
record(FVector::Distance(high, focus) >= 219.9, TEXT("전환 보간 후에도 최소 거리 유지"));
record(solve(1, false).Equals(camera, .1), TEXT("내부 진입 방지 끄면 높은 구도 즉시 해제"));
component->_highViewEnabled = 0;
component->_avoidEnabled = 1;
record(solve(1, false).Equals(camera, .1), TEXT("내부 진입 방지 끄면 좌우 회피도 작동하지 않음"));
component->_avoidEnabled = 0;
component->_highViewEnabled = 1;
component->_fadeEnabled = 1;
component->_collisionPolicy = 0;
component->ResetCameraState();
auto const fadedFraming = solve(1);
record(fadedFraming.Equals(camera, .1), TEXT("구도 유지 우선은 지원 구조물 페이드로 원래 거리 유지"));
component->UpdateVisibility(camera, focus, 0);
record(data(24) == 1, TEXT("구도 유지에 사용한 페이드가 실제 배경 마스크에 적용"));
component->_minimumOpacity = 1;
component->_highViewEnabled = 0;
component->ResetCameraState();
record(!solve(.1F).Equals(camera, 1), TEXT("불투명도 1인 페이드를 시야 확보 성공으로 간주하지 않음"));
component->_minimumOpacity = .2F;
component->_highViewEnabled = 1;
component->_fadeTrigger = 1;
wall->SetActorLocation(focus + FVector(550, 0, 110));
component->ResetCameraState();
solve(0);
component->UpdateVisibility(camera, focus, 0);
record(data(24) == 0, TEXT("최소 거리 조건이면 먼 장애물은 즉시 페이드하지 않음"));
wall->SetActorLocation(focus + FVector(100, 0, 20));
component->ResetCameraState();
solve(0);
component->UpdateVisibility(camera, focus, 0);
record(data(24) == 1, TEXT("최소 거리 도달 시 페이드 자동 사용"));
solve(0, false);
component->UpdateVisibility(camera, focus, 0);
record(data(24) == 1, TEXT("충돌 기능을 꺼도 페이드는 일반 가림으로 독립 작동"));
component->_fadeEnabled = 0;
component->UpdateVisibility(camera, focus, 0);
component->_fadeTrigger = 0;
component->_highViewEnabled = 0;
component->ResetCameraState();
auto const noHigh = solve(1);
record(noHigh.Z-focus.Z < 100, TEXT("높은 구도 끄기 준수"));
wall->SetActorLocation(focus + FVector(150, 0, 20));
component->ResetCameraState();
auto const offsetFocus = focus + FVector(100, 0, 0);
auto const offsetResult = component->ResolveCamera(offsetFocus, camera, 0, true, false, 30, 5, 60, 16.0F/9.0F);
record(FVector::Distance(offsetResult,focus)>=219.9,
	TEXT("주목 기준점이 달라도 최소 거리는 PC를 기준으로 적용"));
wall->SetActorLocation(focus + FVector(100, 0, 20));
component->_highViewEnabled = 1;
component->ResetCameraState();
auto const manualSafe = solve(1, true, true);
record(manualSafe.Z-focus.Z < 100, TEXT("직접 조작 중에는 높은 구도 자동 전환 중단"));
auto const bodyCenter = character->GetMesh()->Bounds.Origin;
auto const protectedCamera = component->ResolveCamera(focus, bodyCenter, 0, false, false, 30, 5, 60, 16.0F/9.0F);
record(!protectedCamera.Equals(bodyCenter, 1) && FVector::Distance(protectedCamera, bodyCenter) > 30,
	TEXT("모든 충돌 옵션을 꺼도 PC 내부 진입 방지"));
wall->SetActorLocation(focus + FVector(10000, 0, 0));
component->ResetCameraState();
auto const directClose = focus + FVector(170, 0, 100);
record(component->ResolveCamera(focus, directClose, 0, true, false, 30, 5, 60, 16.0F/9.0F).Equals(directClose, .1),
	TEXT("사용자가 지정한 가까운 줌을 자동 최소 거리로 밀어내지 않음"));
wall->SetActorLocation(focus + FVector(100, 0, 20));
component->ResetCameraState();
for (int32 frame = 0; frame < 90; ++frame)
{
	solve(1.0F/60);
}
wall->SetActorLocation(focus + FVector(10000, 0, 0));
auto const held = solve(.1F);
record(held.Z - focus.Z > 100, TEXT("가림이 잠깐 해제돼도 보정 구도 유지"));
auto returned = held;
for (int32 frame = 0; frame < 240; ++frame)
{
	returned = solve(1.0F/60);
}
record(returned.Equals(camera, 2), TEXT("가림 해제 후 원래 구도 복귀 완료"));
wall->SetActorLocation(focus + FVector(100, 0, 20));
TObjectPtr<AActor> const ceiling = GetWorld()->SpawnActor<AActor>();
TObjectPtr<UBoxComponent> const ceilingBox = NewObject<UBoxComponent>(ceiling);
ceiling->SetRootComponent(ceilingBox);
ceiling->AddInstanceComponent(ceilingBox);
ceilingBox->SetBoxExtent(FVector(1000, 1000, 10));
ceilingBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
ceilingBox->SetCollisionResponseToAllChannels(ECR_Ignore);
ceilingBox->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
ceilingBox->RegisterComponent();
ceiling->SetActorLocation(focus + FVector(0, 0, 180));
component->ResetCameraState();
auto underCeiling = solve(0);
for (int32 frame = 0; frame < 90; ++frame)
{
	underCeiling = solve(1.0F/60);
}
record(underCeiling.Z < focus.Z + 160, TEXT("낮은 천장을 뚫는 높은 구도는 선택하지 않음"));
ceiling->Destroy();
for (int32 const fps : {30, 60, 120})
{
	component->ResetCameraState();
	auto sampled = solve(0);
	for (int32 frame = 0; frame < fps * 2; ++frame)
	{
		sampled = solve(1.0F / fps);
	}
	record(sampled.Z-focus.Z > 100 && FVector::Distance(sampled, focus) >= 219.9,
		FString::Printf(TEXT("%d FPS에서 안전한 높은 구도 확보"), fps));
}
wall->SetActorLocation(focus + FVector(100, 0, 110));
component->_fadeEnabled = 1;
component->_fadeMode = 0;
component->ResetCameraState();
solve(0);
component->UpdateVisibility(camera, focus, 0);
record(data(24) == 1, TEXT("중앙 기준선 밖에서 머리를 가리는 대상에도 실제 페이드 적용"));
component->_fadeEnabled = 0;
component->UpdateVisibility(camera, focus, 0);
component->ResetCameraState();
auto pointOccluded = solve(0);
for (int32 frame = 0; frame < 90; ++frame)
{
	pointOccluded = solve(1.0F/60);
}
record(!pointOccluded.Equals(camera, 1) && FVector::Distance(pointOccluded, focus) >= 219.9,
	TEXT("시선 기준선이 비어 있어도 실제 머리·몸통 가림에 대처"));
wall->SetActorLocation(focus + FVector(100, 0, 20));
component->ResetCameraState();
for (int32 frame = 0; frame < 90; ++frame)
{
	solve(1.0F/60);
}
auto const movedLocation = character->GetActorLocation();
auto const movementDelta = FVector(0, 60, 0);
character->SetActorLocation(movedLocation + movementDelta);
auto movedCamera = camera;
for (int32 frame = 0; frame < 90; ++frame)
{
	movedCamera = component->ResolveCamera(focus + movementDelta, camera + movementDelta, 1.0F/60,
		true, false, 30, 5, 60, 16.0F/9.0F);
}
record(movedCamera.Z-focus.Z > 100 && FVector::Distance(movedCamera, focus + movementDelta) >= 219.9,
	TEXT("좁은 공간에서 PC 이동 후에도 최소 거리와 시야 보정 유지"));
character->SetActorLocation(movedLocation);
component->ResetCameraState();
component->_highViewEnabled = 0;
TObjectPtr<UBoxComponent> const enclosing = NewObject<UBoxComponent>(wall);
wall->AddInstanceComponent(enclosing);
enclosing->SetBoxExtent(FVector(80, 500, 500));
enclosing->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
enclosing->SetCollisionResponseToAllChannels(ECR_Ignore);
enclosing->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
enclosing->RegisterComponent();
enclosing->SetWorldLocation(focus);
wall->SetActorLocation(focus + FVector(10000, 0, 0));
auto const initiallyOverlapping = solve(0);
record(FVector::Distance(initiallyOverlapping, focus) >= 219.9,
	TEXT("검사 시작점이 겹쳐도 카메라 거리를 0으로 만들지 않음"));
enclosing->DestroyComponent();
component->Restore();
