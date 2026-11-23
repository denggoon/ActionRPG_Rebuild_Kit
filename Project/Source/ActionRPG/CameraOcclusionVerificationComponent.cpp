#include "CameraOcclusionVerificationComponent.h"
#include "CameraOcclusionComponent.h"
#include "CameraOcclusionZone.h"
#include "CameraSetting.h"
#include "CameraSettingsPreset.h"
#include "TestLevelCharacter.h"
#include "CameraSettingsWidget.h"
#include "Camera/CameraTypes.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/ExpandableArea.h"
#include "Components/ScrollBox.h"
#include "Blueprint/WidgetTree.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"
#include "HAL/FileManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/OutputDeviceNull.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonReader.h"
#include "HAL/PlatformMisc.h"

UCameraOcclusionVerificationComponent::UCameraOcclusionVerificationComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCameraOcclusionVerificationComponent::BeginPlay()
{
	Super::BeginPlay();
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyTreeSilhouette")))
    {
        GetWorld()->GetTimerManager().SetTimer(_timer,this,&UCameraOcclusionVerificationComponent::VerifyTrees,.25F,true,6.0F);
    }
    else if (FParse::Param(FCommandLine::Get(), TEXT("CaptureRealOcclusion")))
    {
        GetWorld()->GetTimerManager().SetTimer(_timer, this, &UCameraOcclusionVerificationComponent::CaptureRealOcclusion, .75F, true, 3.0F);
    }
    else if (FParse::Param(FCommandLine::Get(), TEXT("CaptureSilhouetteTerrain")))
	{
		GetWorld()->GetTimerManager().SetTimer(_timer, this, &UCameraOcclusionVerificationComponent::CaptureTerrain, .6F, true, 2.0F);
	}
	else if (FParse::Param(FCommandLine::Get(), TEXT("CaptureCameraOcclusion")))
	{
		GetWorld()->GetTimerManager().SetTimer(_timer, this, &UCameraOcclusionVerificationComponent::Capture, 1.0F, true, 2.0F);
	}
	else
	{
		GetWorld()->GetTimerManager().SetTimer(_timer, this, &UCameraOcclusionVerificationComponent::Verify, 2.0F, false);
	}
}

void UCameraOcclusionVerificationComponent::Capture()
{
#if !UE_BUILD_SHIPPING
	TObjectPtr<ATestLevelCharacter> const character = CastChecked<ATestLevelCharacter>(GetOwner());
	auto const directory = FPaths::ProjectSavedDir() / TEXT("CameraOcclusionCaptures");
	IFileManager::Get().MakeDirectory(*directory, true);
	if (_captureStep == 0)
	{
		_captureOrigin = character->GetActorLocation();
		character->GetCharacterMovement()->DisableMovement();
		character->SetCameraSetting(TEXT("CollisionEnabled"), 0);
		character->SetCameraSetting(TEXT("OcclusionFade"), 0);
		character->SetCameraSetting(TEXT("OcclusionSilhouette"), 0);
		character->SetCameraSetting(TEXT("OcclusionAvoid"), 0);
		FMinimalViewInfo view;
		character->CalcCamera(0, view);
		auto const focus = character->GetActorLocation() + FVector(0, 0, 35);
		_captureWall = GetWorld()->SpawnActor<AActor>();
		TObjectPtr<UStaticMeshComponent> const mesh = NewObject<UStaticMeshComponent>(_captureWall);
		_captureWall->SetRootComponent(mesh);
		_captureWall->AddInstanceComponent(mesh);
		mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		mesh->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Camera/Occlusion/M_OcclusionTest.M_OcclusionTest")));
		mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		mesh->SetCollisionObjectType(ECC_WorldStatic);
		mesh->SetCollisionResponseToAllChannels(ECR_Block);
		mesh->RegisterComponent();
		_captureWall->SetActorLocation(FMath::Lerp(focus, view.Location, .5));
		_captureWall->SetActorRotation(FRotator(0, (view.Location - focus).Rotation().Yaw, 0));
		_captureWall->SetActorScale3D(FVector(.3, 4, 5));
	}
	else if (_captureStep == 1 || _captureStep == 3 || _captureStep == 5 || _captureStep == 7 || _captureStep == 9)
	{
		auto const names = TArray<FString>{TEXT("Blocked"), TEXT("FullFade"), TEXT("LocalDither"), TEXT("LocalCutout"), TEXT("Silhouette")};
		FScreenshotRequest::RequestScreenshot(directory / (names[(_captureStep - 1) / 2] + TEXT(".png")), false, false);
	}
	else if (_captureStep == 2)
	{
		character->SetCameraSetting(TEXT("OcclusionDisplay"), 1);
		character->SetCameraSetting(TEXT("OcclusionOpacity"), .2F);
	}
	else if (_captureStep == 4)
	{
		character->SetCameraSetting(TEXT("OcclusionDisplay"), 2);
		character->SetCameraSetting(TEXT("OcclusionOpacity"), .35F);
		character->SetCameraSetting(TEXT("OcclusionRadius"), 90);
	}
	else if (_captureStep == 6)
    {
        character->SetCameraSetting(TEXT("OcclusionDisplay"), 3);
    }
    else if (_captureStep == 8)
	{
		character->SetCameraSetting(TEXT("OcclusionDisplay"), 4);
	}
	else if (_captureStep == 10)
	{
		_captureWall->Destroy();
		character->ResetCameraSettings();
		TObjectPtr<APlayerController> const controller = CastChecked<APlayerController>(character->GetController());
		auto const widgetClass = LoadClass<UCameraSettingsWidget>(nullptr, TEXT("/Game/UI/HUD/WBP_CameraSettings.WBP_CameraSettings_C"));
		_capturePanel = CreateWidget<UCameraSettingsWidget>(controller, widgetClass);
		_capturePanel->AddToViewport(1000);
		_capturePanel->SetExpanded(true);
        character->SetCameraSetting(TEXT("OcclusionDisplay"), 2);
		_capturePanel->WidgetTree->ForEachWidget([](TObjectPtr<UWidget> const widget)
		{
			if (TObjectPtr<UExpandableArea> const area = Cast<UExpandableArea>(widget); IsValid(area))
			{
				area->SetIsExpanded(area->GetFName() == TEXT("OcclusionDisplaySection"));
			}
		});
		TObjectPtr<UScrollBox> const scroll = CastChecked<UScrollBox>(_capturePanel->WidgetTree->FindWidget(TEXT("SettingsScroll")));
		scroll->ScrollWidgetIntoView(_capturePanel->WidgetTree->FindWidget(TEXT("OcclusionDisplaySection")), false, EDescendantScrollDestination::TopOrLeft);
	}
	else if (_captureStep == 11)
	{
		FScreenshotRequest::RequestScreenshot(directory / TEXT("Panel.png"), true, false);
	}
	else if (_captureStep == 12)
	{
		_capturePanel->RemoveFromParent();
		character->SetCameraSetting(TEXT("CollisionEnabled"), 0);
		character->SetCameraSetting(TEXT("OcclusionFade"), 0);
		character->SetCameraSetting(TEXT("OcclusionSilhouette"), 0);
		character->SetCameraSetting(TEXT("RecoveryMinimum"), 500);
		character->SetCameraSetting(TEXT("RecoveryHighView"), 0);
		character->SetCameraSetting(TEXT("RecoveryHighHeight"), 500);
		character->SetCameraSetting(TEXT("RecoveryHighDelay"), .1F);
		FMinimalViewInfo view;
		character->CalcCamera(0, view);
		auto const focus = character->GetActorLocation() + FVector(0, 0, 35);
		auto const direction = FVector(view.Location.X-focus.X, view.Location.Y-focus.Y, 0).GetSafeNormal();
		_captureWall = GetWorld()->SpawnActor<AActor>();
		TObjectPtr<UStaticMeshComponent> const mesh = NewObject<UStaticMeshComponent>(_captureWall);
		_captureWall->SetRootComponent(mesh);
		_captureWall->AddInstanceComponent(mesh);
		mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		mesh->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Camera/Occlusion/M_OcclusionTest.M_OcclusionTest")));
		mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		mesh->SetCollisionObjectType(ECC_WorldStatic);
		mesh->SetCollisionResponseToAllChannels(ECR_Block);
		mesh->RegisterComponent();
		_captureWall->SetActorLocation(focus + direction * 120 + FVector(0, 0, 20));
		_captureWall->SetActorRotation(FRotator(0, direction.Rotation().Yaw, 0));
		_captureWall->SetActorScale3D(FVector(.3, 6, 1.5));
		character->SetCameraSetting(TEXT("CollisionEnabled"), 1);
	}
	else if (_captureStep == 13)
	{
		FScreenshotRequest::RequestScreenshot(directory / TEXT("MinimumDistance.png"), false, false);
	}
	else if (_captureStep == 14)
	{
		character->SetCameraSetting(TEXT("RecoveryHighView"), 1);
	}
	else if (_captureStep == 15)
	{
		FScreenshotRequest::RequestScreenshot(directory / TEXT("HighView.png"), false, false);
	}
	else if (_captureStep == 16)
	{
		character->SetActorLocation(_captureOrigin + FVector(60, 0, 0));
	}
	else if (_captureStep == 17)
	{
		FScreenshotRequest::RequestScreenshot(directory / TEXT("NarrowMovement.png"), false, false);
	}
	else if (_captureStep == 18)
	{
		character->SetCameraSetting(TEXT("CollisionEnabled"), 0);
	}
	else if (_captureStep == 19)
	{
		FScreenshotRequest::RequestScreenshot(directory / TEXT("RecoveryDisabled.png"), false, false);
	}
	else if (_captureStep == 20)
	{
		_captureWall->Destroy();
		character->SetActorLocation(_captureOrigin);
		character->ResetCameraSettings();
		_capturePanel->AddToViewport(1000);
		_capturePanel->SetExpanded(true);
		_capturePanel->WidgetTree->ForEachWidget([](TObjectPtr<UWidget> const widget)
		{
			if (TObjectPtr<UExpandableArea> const area = Cast<UExpandableArea>(widget); IsValid(area))
			{
				area->SetIsExpanded(area->GetFName() == TEXT("OcclusionDisplaySection"));
			}
		});
		TObjectPtr<UScrollBox> const scroll = CastChecked<UScrollBox>(_capturePanel->WidgetTree->FindWidget(TEXT("SettingsScroll")));
		scroll->ScrollWidgetIntoView(_capturePanel->WidgetTree->FindWidget(TEXT("OcclusionDisplaySection")), false, EDescendantScrollDestination::TopOrLeft);
	}
	else if (_captureStep == 21)
	{
		FScreenshotRequest::RequestScreenshot(directory / TEXT("RecoveryOptions.png"), true, false);
	}
	else if (_captureStep == 22)
	{
		_capturePanel->RemoveFromParent();
		character->SetCameraSetting(TEXT("CollisionEnabled"), 0);
		character->SetCameraSetting(TEXT("OcclusionFade"), 0);
		character->SetCameraSetting(TEXT("OcclusionSilhouette"), 1);
		character->SetCameraSetting(TEXT("RecoveryHighView"), 0);
	}
	else if (_captureStep >= 23 && _captureStep <= 28)
	{
		FScreenshotRequest::RequestScreenshot(directory / FString::Printf(TEXT("ClearSilhouette-%d.png"), _captureStep-23), false, false);
	}
	else if (_captureStep == 29)
	{
		character->SetCameraSetting(TEXT("OcclusionSilhouette"), 0);
	}
	else if (_captureStep == 30)
	{
		FScreenshotRequest::RequestScreenshot(directory / TEXT("ClearSilhouette-Off.png"), false, false);
	}
    else if (_captureStep == 31)
    {
        _capturePanel->AddToViewport(1000);
        _capturePanel->SetExpanded(true);
        character->SetCameraSetting(TEXT("OcclusionDisplay"), 2);
        auto const scroll = CastChecked<UScrollBox>(_capturePanel->WidgetTree->FindWidget(TEXT("SettingsScroll")));
        scroll->ScrollWidgetIntoView(_capturePanel->WidgetTree->FindWidget(TEXT("OcclusionDisplaySection")), false, EDescendantScrollDestination::TopOrLeft);
    }
    else if (_captureStep == 32)
    {
        CastChecked<UCameraChoiceBox>(_capturePanel->WidgetTree->FindWidget(TEXT("OcclusionDisplayChoice")))->SetListOpen(true);
    }
    else if (_captureStep == 33)
    {
        FScreenshotRequest::RequestScreenshot(directory / TEXT("ModeDropdown.png"), true, false);
    }
	else
	{
		GetWorld()->GetTimerManager().ClearTimer(_timer);
		FPlatformMisc::RequestExitWithStatus(false, 0);
	}
	++_captureStep;
#endif
}

void UCameraOcclusionVerificationComponent::Verify()
{
#if !UE_BUILD_SHIPPING
	TObjectPtr<ATestLevelCharacter> const character = CastChecked<ATestLevelCharacter>(GetOwner());
	TObjectPtr<UCameraOcclusionComponent> const component = character->FindComponentByClass<UCameraOcclusionComponent>();
	auto const initial = character->CaptureCameraSettings();
	auto const initialLocation = character->GetActorLocation();
	auto const movement = character->GetCharacterMovement()->MovementMode;
	character->GetCharacterMovement()->DisableMovement();
	character->SetActorLocation(initialLocation + FVector(0, 0, 3000));
	component->Restore();
	auto const focus = character->GetActorLocation() + FVector(0, 0, 35);
	auto const camera = focus + FVector(600, 0, 120);
	TObjectPtr<AActor> const wall = GetWorld()->SpawnActor<AActor>();
	TObjectPtr<UStaticMeshComponent> const mesh = NewObject<UStaticMeshComponent>(wall);
	wall->SetRootComponent(mesh);
	wall->AddInstanceComponent(mesh);
	mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	mesh->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Camera/Occlusion/M_OcclusionTest.M_OcclusionTest")));
	mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	mesh->SetCollisionObjectType(ECC_WorldStatic);
	mesh->SetCollisionResponseToAllChannels(ECR_Block);
	mesh->RegisterComponent();
	wall->SetActorScale3D(FVector(0.3, 2, 3));
	wall->SetActorLocation(focus + FVector(300, 0, 60));
	mesh->SetCustomPrimitiveDataFloat(5, 77);
	auto const originalMaterial = mesh->GetMaterial(0);
	auto const originalScale = wall->GetActorScale3D();
	TArray<TSharedPtr<FJsonValue>> results;
	bool passed = true;
	auto const record = [&](bool const success, FString const& label)
	{
		passed &= success;
		auto const result = MakeShared<FJsonObject>();
		result->SetStringField(TEXT("label"), label);
		result->SetBoolField(TEXT("passed"), success);
		results.Add(MakeShared<FJsonValueObject>(result));
		UE_LOG(LogTemp, Display, TEXT("가림 대응 검사 %s: %s"), *label, success ? TEXT("통과") : TEXT("실패"));
	};
	auto const data = [&mesh](int32 const index)
	{
		auto const& values = mesh->GetCustomPrimitiveData().Data;
		return values.IsValidIndex(index) ? values[index] : 0.0F;
	};
	record(component->SupportsFade(mesh), TEXT("지원 재질 감지"));
    for (int32 const mode : {1, 2, 3, 4, 0})
    {
        component->ApplyDisplay(static_cast<float>(mode));
        component->UpdateVisibility(camera, focus, 0);
        auto const masked = mode >= 1 && mode <= 3;
        record(component->GetDisplay() == mode && data(24) == (masked ? 1 : 0)
            && (!masked || data(25) == mode - 1)
            && (mode == 4 ? component->GetSilhouetteAmount() == 1 : component->GetSilhouetteAmount() == 0),
            FString::Printf(TEXT("표시 방식 %d 전환 및 이전 효과 복구"), mode));
    }
	component->_fadeEnabled = 0;
	component->_silhouetteEnabled = 0;
	component->UpdateVisibility(camera, focus, 0);
	record(data(24) == 0, TEXT("끄기 상태에서 원래 표시 유지"));
	component->_fadeEnabled = 1;
	component->UpdateVisibility(camera, focus, 0);
	record(data(24) == 1 && data(25) == 0, TEXT("전체 페이드 감지 및 적용"));
	component->_fadeMode = 1;
	component->_cutoutRadius = 123;
	component->UpdateVisibility(camera, focus, 0);
	record(data(25) == 1 && data(26) == 123, TEXT("PC 주변 제거 방식과 반경 반영"));
	record(mesh->GetMaterial(0) == originalMaterial && wall->GetActorScale3D() == originalScale, TEXT("재질 연결·메시 크기 유지"));
	record(mesh->GetCollisionEnabled() == ECollisionEnabled::QueryOnly, TEXT("가림 제거 중 이동 충돌 설정 유지"));
	component->_fadeEnabled = 0;
	component->UpdateVisibility(camera, focus, 0);
	record(data(24) == 0 && data(5) == 77, TEXT("끄면 마스크 복구·다른 재질 데이터 유지"));
	component->_fadeEnabled = 1;
	component->_fadeDuration = .25F;
	component->UpdateVisibility(camera, focus, .05F);
	record(data(24) > 0 && data(24) < 1, TEXT("페이드 시간에 따른 중간값"));
	component->UpdateVisibility(camera, focus, 1);
	component->UpdateVisibility(camera + FVector(0, 1000, 0), focus, .05F);
	record(data(24) == 1, TEXT("가림 해제 대기로 깜빡임 억제"));
	component->UpdateVisibility(camera + FVector(0, 1000, 0), focus, 1);
	record(data(24) == 0, TEXT("가림 해제 후 표시 복구"));
	wall->Tags.Add(TEXT("CameraOcclusionIgnore"));
	component->UpdateVisibility(camera, focus, 0);
	record(data(24) == 0, TEXT("제외 태그 준수"));
	wall->Tags.Remove(TEXT("CameraOcclusionIgnore"));
	component->_fadeEnabled = 0;
	TObjectPtr<ACameraOcclusionZone> const zone = GetWorld()->SpawnActor<ACameraOcclusionZone>();
	zone->SetActorLocation(character->GetActorLocation());
	zone->_members.Add(wall);
	component->_zoneEnabled = 1;
	component->UpdateVisibility(camera, focus, 0);
	record(data(24) == 1 && data(27) == 0 && data(25) == 0, TEXT("지정 구역만 완전히 숨기기"));
	zone->SetActorLocation(character->GetActorLocation() + FVector(0, 0, 1000));
	component->UpdateVisibility(camera, focus, 1);
	record(data(24) == 0, TEXT("구역을 벗어나면 복구"));
	component->_zoneEnabled = 0;
	zone->Destroy();
	auto const originalDepth = character->GetMesh()->bRenderCustomDepth;
	auto const originalStencil = character->GetMesh()->CustomDepthStencilValue;
	component->_silhouetteEnabled = 1;
	auto const blockingLocation = wall->GetActorLocation();
	wall->SetActorLocation(blockingLocation + FVector(0, 0, 1000));
	component->Restore();
	auto clearFrames = true;
	for (int32 frame = 0; frame < 120; ++frame)
	{
		component->UpdateVisibility(camera, focus, 1.0F / 60);
		FMinimalViewInfo clearView;
		component->ApplyPostProcess(clearView);
		clearFrames &= component->GetSilhouetteAmount() == 0 && clearView.PostProcessSettings.WeightedBlendables.Array.IsEmpty();
	}
	record(clearFrames, TEXT("가림 없는 120프레임은 실루엣 후처리 미적용"));
	TObjectPtr<AActor> const foliage = GetWorld()->SpawnActor<AActor>();
	TObjectPtr<UInstancedStaticMeshComponent> const instances = NewObject<UInstancedStaticMeshComponent>(foliage);
	foliage->SetRootComponent(instances);
	foliage->AddInstanceComponent(instances);
	instances->SetStaticMesh(mesh->GetStaticMesh());
	instances->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	instances->SetCollisionObjectType(ECC_WorldStatic);
	instances->SetCollisionResponseToAllChannels(ECR_Block);
	instances->RegisterComponent();
	instances->AddInstance(FTransform(FQuat::Identity, blockingLocation, FVector(.3, 2, 3)), true);
	component->UpdateVisibility(camera, focus, 0);
	record(component->GetSilhouetteAmount() == 0, TEXT("인스턴스 식생만 앞에 있으면 실루엣 활성화 안 함"));
	foliage->Destroy();
	wall->SetActorLocation(blockingLocation);
	component->Restore();
	component->UpdateVisibility(camera, focus, .1F);
	auto singleConfirmationStayedOff = component->GetSilhouetteAmount() == 0;
	for (int32 frame = 0; frame < 5; ++frame)
	{
		component->UpdateVisibility(camera, focus, 1.0F / 60);
		singleConfirmationStayedOff &= component->GetSilhouetteAmount() == 0;
	}
	wall->SetActorLocation(blockingLocation + FVector(0, 0, 1000));
	component->UpdateVisibility(camera, focus, .1F);
	record(singleConfirmationStayedOff && component->GetSilhouetteAmount() == 0,
		TEXT("한 번의 가림 결과를 캐시해도 다음 정밀 확인 전에는 실루엣 미표시"));
	wall->SetActorLocation(blockingLocation);
	component->UpdateVisibility(camera, focus, 1.0F / 60);
	record(component->GetSilhouetteAmount() == 0, TEXT("한 프레임의 가림은 즉시 점멸시키지 않음"));
	auto const queryCount = component->GetSilhouetteQueryCount();
	for (int32 frame = 0; frame < 30; ++frame)
	{
		component->UpdateVisibility(camera, focus, 1.0F / 60);
	}
	record(component->GetSilhouetteAmount() == 1, TEXT("지속적인 구조물 가림은 실루엣 활성화"));
	record(component->GetSilhouetteQueryCount() - queryCount <= 5, TEXT("정밀 실루엣 검사는 초당 10회 이하"));
	wall->SetActorLocation(blockingLocation + FVector(0, 0, 1000));
	component->UpdateVisibility(camera, focus, 1.0F / 60);
	record(component->GetSilhouetteAmount() > 0, TEXT("가림 경계의 한 프레임 이탈은 표시 유지"));
	for (int32 frame = 0; frame < 60; ++frame)
	{
		component->UpdateVisibility(camera, focus, 1.0F / 60);
	}
	record(component->GetSilhouetteAmount() == 0, TEXT("가림 해제 후 후처리 완전 종료"));
	wall->SetActorLocation(blockingLocation);
	component->UpdateVisibility(camera, focus, 0);
	FMinimalViewInfo view;
	component->ApplyPostProcess(view);
	record(character->GetMesh()->CustomDepthStencilValue == 240 && view.PostProcessSettings.WeightedBlendables.Array.Num() > 0,
		TEXT("PC 실루엣과 전용 후처리 연결"));
	component->_silhouetteEnabled = 0;
	component->UpdateVisibility(camera, focus, 0);
	record(character->GetMesh()->bRenderCustomDepth == originalDepth && character->GetMesh()->CustomDepthStencilValue == originalStencil,
		TEXT("실루엣 끄면 이전 깊이·스텐실 복구"));
	component->_avoidEnabled = 1;
	component->_avoidAngle = 35;
	component->_avoidDelay = .1F;
	component->_highViewEnabled = 0;
	component->_minimumDistance = 500;
	component->ResetCameraState();
	auto const avoided = component->ResolveCamera(focus, camera, 1, true, false, 30, 5, 60, 16.0F/9.0F);
	record(!avoided.Equals(camera, .1) && FMath::Abs((avoided-focus).Rotation().Yaw) <= 35.1F, TEXT("회피 각도 제한 내 우회"));
	component->_avoidAngle = 5;
	auto const limited = component->ResolveCamera(focus, camera, .01F, true, false, 30, 5, 60, 16.0F/9.0F);
	record(FMath::Abs((limited-focus).Rotation().Yaw) <= 5.1F, TEXT("회피 중 최대 각도를 낮추면 즉시 제한"));
	auto const manual = component->ResolveCamera(focus, camera, 1, true, true, 30, 5, 60, 16.0F/9.0F);
	record(FMath::Abs((manual-focus).Rotation().Yaw) < .1, TEXT("직접 회전 시 자동 회피 개입 중단"));
	component->_avoidEnabled = 0;
	record(component->ResolveCamera(focus, camera, 1, false, false, 30, 5, 60, 16.0F/9.0F).Equals(camera, .1), TEXT("내부 진입 방지 끄면 자동 회피 중단"));
	FString error;
	auto values = initial;
	values[TEXT("CollisionEnabled")] = 0;
	values[TEXT("OcclusionDisplay")] = 0;
	values[TEXT("OcclusionFade")] = 0;
    values[TEXT("OcclusionSilhouette")] = 0;
	values[TEXT("RecoveryHighView")] = 0;
	character->ApplyCameraSettings(values, error);
	character->CalcCamera(0, view);
	auto const intended = view.Location;
	auto const origin = character->GetActorLocation() + FVector(values[TEXT("TrackingX")], values[TEXT("TrackingY")], values[TEXT("TrackingZ")] + 40);
	wall->SetActorLocation(FMath::Lerp(origin, intended, .5));
	wall->SetActorScale3D(FVector(1));
	character->SetCameraSetting(TEXT("CollisionEnabled"), 1);
	character->CalcCamera(.016F, view);
    record(FVector::Distance(origin,view.Location)>FVector::Distance(origin,intended)*.95,TEXT("충돌 옵션을 켠 첫 프레임의 과도한 당김 방지"));
    for (int32 frame=0;frame<90;++frame)
    {
        character->CalcCamera(1.0F/60,view);
    }
    record(FVector::Distance(origin,view.Location)<FVector::Distance(origin,intended)*.7,TEXT("실제 카메라 자동 당김 한도 안에서 완만한 거리 보정"));
	character->SetCameraSetting(TEXT("CollisionEnabled"), 0);
	character->CalcCamera(0, view);
	record(view.Location.Equals(intended, .1), TEXT("내부 진입 방지 끄기 실제 반영"));
#include "CameraRecoveryVerification.inl"
#include "CameraOptimizationVerification.inl"
#include "CameraSmoothCollisionVerification.inl"
	auto const path = FPaths::ProjectSavedDir() / TEXT("CameraOcclusionPresetVerification.json");
	record(FCameraSettingsPreset::Save(path, initial, error), TEXT("현재 버전 내보내기"));
	TMap<FName, float> loaded;
	record(FCameraSettingsPreset::Load(path, loaded, error) && loaded.OrderIndependentCompareEqual(initial), TEXT("가림 설정 파일 왕복"));
	FString json;
	FFileHelper::LoadFileToString(json, *path);
	TSharedPtr<FJsonObject> root;
	FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json), root);
    if (root.IsValid())
    {
        root->SetNumberField(TEXT("version"), 8);
        auto const object = root->GetObjectField(TEXT("settings"));
        object->RemoveField(TEXT("OcclusionDisplay"));
        object->SetNumberField(TEXT("OcclusionFade"), 1);
        object->SetNumberField(TEXT("OcclusionMode"), 1);
        object->SetNumberField(TEXT("OcclusionSilhouette"), 1);
        FJsonSerializer::Serialize(root.ToSharedRef(), TJsonWriterFactory<>::Create(&json));
        FFileHelper::SaveStringToFile(json, *path);
        record(FCameraSettingsPreset::Load(path, loaded, error) && loaded.FindRef(TEXT("OcclusionDisplay")) == 2,
            TEXT("이전 주변 제거와 실루엣 동시 사용은 주변 디더링으로 변환"));
    }
	if (root.IsValid())
	{
		root->SetNumberField(TEXT("version"), 2);
		auto const object = root->GetObjectField(TEXT("settings"));
        object->RemoveField(TEXT("DragYawLock"));
    object->RemoveField(TEXT("DragPitchLock"));
    object->RemoveField(TEXT("Projection"));
        object->RemoveField(TEXT("OrthoWidth"));
#define CAMERA_REVIEW_SETTING(id, label, group, minimum, maximum, step, value, initialValue) object->RemoveField(TEXT(#id));
#include "CameraOcclusionSettings.inl"
#undef CAMERA_REVIEW_SETTING
		FJsonSerializer::Serialize(root.ToSharedRef(), TJsonWriterFactory<>::Create(&json));
		FFileHelper::SaveStringToFile(json, *path);
		record(FCameraSettingsPreset::Load(path, loaded, error) && loaded[TEXT("OcclusionFade")] == 0 && loaded[TEXT("OcclusionSilhouette")] == 0,
			TEXT("버전 2 불러오기 호환"));
	}
	FCameraSettingsPreset::Save(path, initial, error);
	FFileHelper::LoadFileToString(json, *path);
	FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json), root);
	if (root.IsValid())
	{
		root->SetNumberField(TEXT("version"), 3);
		auto const object = root->GetObjectField(TEXT("settings"));
        object->RemoveField(TEXT("OcclusionDisplay"));
        object->RemoveField(TEXT("DragYawLock"));
    object->RemoveField(TEXT("DragPitchLock"));
    object->RemoveField(TEXT("Projection"));
        object->RemoveField(TEXT("OrthoWidth"));
#define CAMERA_REVIEW_SETTING(id, label, group, minimum, maximum, step, value, initialValue) object->RemoveField(TEXT(#id));
#include "CameraRecoverySettings.inl"
#undef CAMERA_REVIEW_SETTING
		FJsonSerializer::Serialize(root.ToSharedRef(), TJsonWriterFactory<>::Create(&json));
		FFileHelper::SaveStringToFile(json, *path);
		record(FCameraSettingsPreset::Load(path, loaded, error) && loaded[TEXT("RecoveryHighView")] == 0
			&& loaded[TEXT("OcclusionFade")] == initial[TEXT("OcclusionFade")], TEXT("버전 3은 기존 가림 값을 보존하고 새 구도 기능만 보충"));
	}
	component->Restore();
	wall->Destroy();
	character->SetActorLocation(initialLocation);
	character->GetCharacterMovement()->SetMovementMode(movement);
	character->ApplyCameraSettings(initial, error);
#include "CameraRetiredSettingsVerification.inl"

	auto const report = MakeShared<FJsonObject>();
	report->SetBoolField(TEXT("passed"), passed);
	report->SetNumberField(TEXT("checks"), results.Num());
	report->SetArrayField(TEXT("results"), results);
	FJsonSerializer::Serialize(report, TJsonWriterFactory<>::Create(&json));
	FFileHelper::SaveStringToFile(json, *(FPaths::ProjectSavedDir() / TEXT("CameraOcclusionVerification.json")));
	FPlatformMisc::RequestExitWithStatus(false, passed ? 0 : 1);
#endif
}
