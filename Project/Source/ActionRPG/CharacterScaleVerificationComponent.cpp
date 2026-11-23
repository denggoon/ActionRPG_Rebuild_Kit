#include "CharacterScaleVerificationComponent.h"
#include "AmbientNpcActor.h"
#include "TestLevelCharacter.h"
#include "CharacterCombatComponent.h"
#include "CharacterLocomotionAnimInstance.h"
#include "WeaponPresentationComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void UCharacterScaleVerificationComponent::Initialize(ATestLevelCharacter& character)
{
	_character = &character;
	_start = GetWorld()->GetTimeSeconds();
	GetWorld()->GetTimerManager().SetTimer(_timer, this, &UCharacterScaleVerificationComponent::Update, 1.0F / 60, true);
}

void UCharacterScaleVerificationComponent::Record(bool const passed, FString const& description)
{
	_passed &= passed;
	_reports.Add(FString::Printf(TEXT("{\"check\":\"%s\",\"passed\":%s}"), *description, passed ? TEXT("true") : TEXT("false")));
	UE_LOG(LogTemp, Display, TEXT("크기 검사: %s 결과=%d"), *description, passed);
}

void UCharacterScaleVerificationComponent::Update()
{
	auto const time = GetWorld()->GetTimeSeconds() - _start;
	auto& character = *_character;
	auto const& mesh = *character.GetMesh();
	auto const& capsule = *character.GetCapsuleComponent();
	auto const& movement = *character.GetCharacterMovement();
	TObjectPtr<UCharacterLocomotionAnimInstance> const animation = Cast<UCharacterLocomotionAnimInstance>(mesh.GetAnimInstance());
	if (_stage == 0 && time > 2)
	{
		auto const height = mesh.GetSkeletalMeshAsset()->GetBounds().BoxExtent.Z * 2 * mesh.GetComponentScale().Z;
		Record(height > 270 && height < 280 && character.GetActorScale3D().Equals(FVector::OneVector), TEXT("성인 NPC에 맞춘 키와 독립된 물리 이동 배율"));
		Record(capsule.GetScaledCapsuleHalfHeight() * 2 >= height && FMath::IsNearlyEqual(mesh.GetRelativeLocation().Z, -capsule.GetUnscaledCapsuleHalfHeight()), TEXT("머리까지 감싸는 충돌과 발바닥 기준점"));
		TObjectPtr<AAmbientNpcActor> reference;
		for (TActorIterator<AAmbientNpcActor> iterator(GetWorld()); iterator; ++iterator)
		{
			if (iterator->ActorHasTag(TEXT("Innkeeper")) && iterator->GetActorLocation().Size2D() > 1000)
			{
				reference = *iterator;
				break;
			}
		}
		if (IsValid(reference))
		{
			auto const npcHeight = reference->_mesh->GetSkeletalMeshAsset()->GetBounds().BoxExtent.Z * 2 * reference->_mesh->GetComponentScale().Z;
			Record(FMath::Abs(height / npcHeight - 1) < 0.03, TEXT("배치된 성인 NPC와 키 차이 3퍼센트 이내"));
			_origin = character.GetActorLocation() + FVector(0, 0, 2000);
			TObjectPtr<AStaticMeshActor> const floor = GetWorld()->SpawnActor<AStaticMeshActor>(_origin - FVector(0, 0, 50), FRotator::ZeroRotator);
			floor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			floor->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			floor->SetActorScale3D(FVector(50, 50, 1));
			floor->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
			_comparison = GetWorld()->SpawnActor<AAmbientNpcActor>(_origin + FVector(0, 220, 0), FRotator(0, -135, 0));
			_comparison->_mesh->SetSkeletalMesh(reference->_mesh->GetSkeletalMeshAsset());
			_comparison->_mesh->SetAnimInstanceClass(reference->_mesh->GetAnimInstance()->GetClass());
			_comparison->SetActorTickEnabled(false);
			_comparison->SetActorScale3D(reference->GetActorScale3D());
			_comparison->SetActorEnableCollision(false);
			character.SetActorLocation(_origin + FVector(0, 0, capsule.GetScaledCapsuleHalfHeight() + 2), false, nullptr, ETeleportType::TeleportPhysics);
			character.SetActorRotation(FRotator(0, -135, 0));
			character.SetCameraStateForVerification(0, 0, 18);
		}
		else
		{
			Record(false, TEXT("배치된 비교 NPC 존재"));
		}
		++_stage;
	}
	if (_stage == 1 && time > 3)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/CharacterScaleComparison.png"), true, false);
		Record(FMath::Abs(character.GetActorLocation().Z - capsule.GetScaledCapsuleHalfHeight() - _origin.Z) < 5, TEXT("지면에 선 발 위치"));
		++_stage;
	}
	if (_stage == 2 && time > 4)
	{
		character.SetVirtualMovementInput(FVector2D(1, 0));
		++_stage;
	}
	if (_stage == 3 && time > 4.8F)
	{
		Record(character.GetVelocity().Size2D() > 700 && character.GetVelocity().Size2D() < 740
			&& IsValid(animation) && FMath::IsNearlyEqual(animation->_movementPlayRate, 1.0F, 0.02F), TEXT("체격에 맞춘 이동 속도와 원래 모션 빠르기"));
		character.SetVirtualMovementInput(FVector2D::ZeroVector);
		++_stage;
	}
	if (_stage == 4 && time > 6)
	{
		character.RequestJump();
		++_stage;
	}
	if (_stage == 5)
	{
		if (time > 6.15F)
		{
			character.StopJumping();
		}
		_maximumJumpHeight = FMath::Max(_maximumJumpHeight, static_cast<float>(character.GetActorLocation().Z - capsule.GetScaledCapsuleHalfHeight() - _origin.Z));
		if (time > 8)
		{
			Record(_maximumJumpHeight > 350 && _maximumJumpHeight < 390 && movement.IsMovingOnGround(), TEXT("체격에 맞춘 점프 높이와 착지 복귀"));
			character.RequestAttack();
			++_stage;
		}
	}
	if (_stage == 6)
	{
		TObjectPtr<UCharacterCombatComponent> const combat = character.FindComponentByClass<UCharacterCombatComponent>();
		if (combat->GetWeaponVisibility() > 0.5F)
		{
			FVector base;
			FVector tip;
			_weaponVerified |= combat->GetPresentation()->GetBladeSegment(base, tip) && FMath::IsNearlyEqual(static_cast<float>(FVector::Distance(base, tip)), 212.8F, 0.1F);
		}
		if (time > 10)
		{
			Record(_weaponVerified, TEXT("커진 검의 실제 날 전체 212.8cm 추적"));
			character.SetCameraStateForVerification(1, 0, 25);
			++_stage;
		}
	}
	if (_stage == 7 && time > 11)
	{
		TObjectPtr<APlayerController> const controller = Cast<APlayerController>(character.GetController());
		FVector2D screen;
		int32 width = 0;
		int32 height = 0;
		controller->GetViewportSize(width, height);
		auto const visible = controller->ProjectWorldLocationToScreen(mesh.GetSocketLocation(TEXT("Head")), screen, true);
		Record(visible && screen.X > width * 0.1 && screen.X < width * 0.9 && screen.Y > height * 0.1 && screen.Y < height * 0.9, TEXT("최대 확대에서 머리 프레임 유지"));
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/CharacterScaleCloseUp.png"), true, false);
		++_stage;
	}
	if (_stage == 8 && time > 12)
	{
		GetWorld()->GetTimerManager().ClearTimer(_timer);
		auto const report = FString::Printf(TEXT("{\"passed\":%s,\"jumpHeight\":%.2f,\"checks\":[%s]}"), _passed ? TEXT("true") : TEXT("false"), _maximumJumpHeight, *FString::Join(_reports, TEXT(",")));
		FFileHelper::SaveStringToFile(report, *(FPaths::ProjectSavedDir() / TEXT("CharacterScaleVerification.json")));
		UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(), TEXT("quit"));
	}
}
