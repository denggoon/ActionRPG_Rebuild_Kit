#include "ProximityLiftGate.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Camera/CameraActor.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Engine/GameViewportClient.h"

AProximityLiftGate::AProximityLiftGate()
{
	PrimaryActorTick.bCanEverTick = true;
	_root = CreateDefaultSubobject<USceneComponent>(TEXT("GateRoot"));
	_root->SetMobility(EComponentMobility::Static);
	SetRootComponent(_root);
	_frame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GateFrame"));
	_frame->SetupAttachment(_root);
	_frame->SetMobility(EComponentMobility::Static);
	_frame->SetCollisionProfileName(TEXT("BlockAll"));
	_door = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GateDoor"));
	_door->SetupAttachment(_root);
	_door->SetMobility(EComponentMobility::Movable);
	// 메시를 다시 가져와도 문을 막는 간단한 충돌은 유지한다.
	_door->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	_doorCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("DoorCollision"));
	_doorCollision->SetupAttachment(_door);
	_doorCollision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

void AProximityLiftGate::BeginPlay()
{
	Super::BeginPlay();
	_closedPosition = _door->GetRelativeLocation();
	if (IsValid(_door->GetStaticMesh()))
	{
		auto const box = _door->GetStaticMesh()->GetBoundingBox();
		_doorCollision->SetRelativeLocation(box.GetCenter());
		_doorCollision->SetBoxExtent(box.GetExtent());
	}
	auto const bounds = _door->Bounds;
	_entrancePosition = FVector(bounds.Origin.X, bounds.Origin.Y, bounds.Origin.Z - bounds.BoxExtent.Z);
	_closeDistance = FMath::Max(_closeDistance, _openDistance + 50.0F);
#if !UE_BUILD_SHIPPING
	_verify = FParse::Param(FCommandLine::Get(), TEXT("VerifyLiftGate"));
#endif
}

void AProximityLiftGate::Tick(float const deltaSeconds)
{
	Super::Tick(deltaSeconds);
	auto nearest = TNumericLimits<float>::Max();
	for (auto iterator = GetWorld()->GetPlayerControllerIterator(); iterator; ++iterator)
	{
		TObjectPtr<APlayerController> const controller = iterator->Get();
		if (!IsValid(controller) || !IsValid(controller->GetPawn()))
		{
			continue;
		}
		TObjectPtr<APawn> const pawn = controller->GetPawn();
		auto const position = pawn->GetActorLocation();
		// 높은 성벽 위의 플레이어는 지면의 문을 열지 않는다.
		if (FMath::Abs(position.Z - _entrancePosition.Z) < 350.0F)
		{
			nearest = FMath::Min(nearest, static_cast<float>(FVector::Dist2D(position, _entrancePosition)));
		}
	}
	if (nearest <= _openDistance)
	{
		_wantsOpen = true;
	}
	else if (nearest >= _closeDistance)
	{
		_wantsOpen = false;
	}
	auto const target = _wantsOpen ? 1.0F : 0.0F;
	auto const next = FMath::FInterpConstantTo(_openAmount, target, deltaSeconds, 1.0F / FMath::Max(_travelTime, 0.1F));
	if (next != _openAmount)
	{
		_openAmount = next;
		auto const smooth = _openAmount * _openAmount * (3.0F - 2.0F * _openAmount);
		auto const offset = GetActorTransform().InverseTransformVector(FVector::UpVector * _liftHeight * smooth);
		_door->SetRelativeLocation(_closedPosition + offset);
	}
#if !UE_BUILD_SHIPPING
	if (_verify)
	{
		VerifyOperation(deltaSeconds);
	}
#endif
}

#if !UE_BUILD_SHIPPING
void AProximityLiftGate::VerifyOperation(float const deltaSeconds)
{
	_verificationAge += deltaSeconds;
	if (_verificationAge < 1.2F)
	{
		return;
	}
	_verificationAge = 0.0F;
	TObjectPtr<ACharacter> const character = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!IsValid(character))
	{
		return;
	}
	auto const halfHeight = character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	auto const radius = character->GetCapsuleComponent()->GetScaledCapsuleRadius();
	auto const center = _entrancePosition + FVector::UpVector * (halfHeight + 12.0F);
	auto const normal = GetActorRightVector();
	auto const place = [&character, &center, &normal](float const distance)
	{
		character->SetActorLocation(center + normal * distance, false, nullptr, ETeleportType::TeleportPhysics);
	};
	auto const blocked = [&center, &normal, halfHeight, radius, this](float const side = 0.0F)
	{
		FHitResult hit;
		FCollisionQueryParams parameters;
		parameters.AddIgnoredActor(UGameplayStatics::GetPlayerCharacter(this, 0));
		auto const offset = GetActorForwardVector() * side;
		auto const origin = center + offset + (side == 0.0F ? FVector::ZeroVector : FVector::UpVector * 250.0F);
		auto const didHit = GetWorld()->SweepSingleByChannel(hit, origin + normal * 250.0F, origin - normal * 250.0F,
			FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(radius, halfHeight), parameters);
		UE_LOG(LogTemp, Display, TEXT("GATE_CAPSULE_TRACE stage=%d hit=%s component=%s"), _verificationStage,
			didHit ? TEXT("true") : TEXT("false"), *GetNameSafe(hit.GetComponent()));
		return didHit && (side == 0.0F || hit.GetComponent() == _frame);
	};
	switch (_verificationStage)
	{
	case 0:
		place(900.0F);
		{
			auto const cameraPosition = _entrancePosition + normal * 1600.0F + FVector::UpVector * 550.0F;
			auto const cameraRotation = (_entrancePosition + FVector::UpVector * 400.0F - cameraPosition).Rotation();
			TObjectPtr<ACameraActor> const camera = GetWorld()->SpawnActor<ACameraActor>(cameraPosition, cameraRotation);
			UGameplayStatics::GetPlayerController(this, 0)->SetViewTarget(camera);
		}
		break;
	case 1:
		_verificationPassed &= FMath::IsNearlyZero(_openAmount) && blocked();
		place(350.0F);
		break;
	case 2:
		_verificationPassed &= FMath::IsNearlyEqual(_openAmount, 1.0F) && !blocked() && blocked(400.0F);
		place(0.0F);
		FScreenshotRequest::RequestScreenshot(TEXT("LiftGateOpen"), false, false);
		break;
	case 3:
		_verificationPassed &= FMath::IsNearlyEqual(_openAmount, 1.0F);
		place(-350.0F);
		break;
	case 4:
		_verificationPassed &= FMath::IsNearlyEqual(_openAmount, 1.0F) && !blocked();
		place(-550.0F);
		break;
	case 5:
		_verificationPassed &= FMath::IsNearlyEqual(_openAmount, 1.0F);
		place(-900.0F);
		break;
	case 6:
		_verificationPassed &= FMath::IsNearlyZero(_openAmount) && blocked();
		FScreenshotRequest::RequestScreenshot(TEXT("LiftGateClosed"), false, false);
		break;
	case 7:
		place(350.0F);
		break;
	case 8:
	case 9:
		{
			_verificationPassed &= FMath::IsNearlyEqual(_openAmount, 1.0F) && !blocked();
			TObjectPtr<ACameraActor> const camera = Cast<ACameraActor>(UGameplayStatics::GetPlayerController(this, 0)->GetViewTarget());
			if (IsValid(camera))
			{
				auto const side = _verificationStage == 8 ? 1.0F : -1.0F;
				auto const location = _entrancePosition + normal * (900.0F * side)
					+ GetActorForwardVector() * (500.0F * side) + FVector::UpVector * 300.0F;
				camera->SetActorLocation(location);
				camera->SetActorRotation((_entrancePosition + FVector::UpVector * 220.0F - location).Rotation());
				FScreenshotRequest::RequestScreenshot(_verificationStage == 8 ? TEXT("LiftGateFrontOblique") : TEXT("LiftGateRearOblique"), false, false);
			}
		}
		break;
	default:
		FFileHelper::SaveStringToFile(FString::Printf(TEXT("{\"passed\":%s,\"capsuleHeight\":%g,\"liftHeight\":%g,\"openDistance\":%g,\"closeDistance\":%g}"),
			_verificationPassed ? TEXT("true") : TEXT("false"), halfHeight * 2.0F, _liftHeight, _openDistance, _closeDistance),
			*(FPaths::ProjectSavedDir() / TEXT("LiftGateVerification.json")));
		UE_LOG(LogTemp, Display, TEXT("LIFT_GATE_CHECK %s"), _verificationPassed ? TEXT("PASS") : TEXT("FAIL"));
		UKismetSystemLibrary::QuitGame(this, UGameplayStatics::GetPlayerController(this, 0), EQuitPreference::Quit, false);
		_verify = false;
		break;
	}
	++_verificationStage;
}
#endif
