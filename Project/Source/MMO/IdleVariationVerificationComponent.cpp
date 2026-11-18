#include "IdleVariationVerificationComponent.h"
#include "IdleVariationComponent.h"
#include "TestLevelCharacter.h"
#include "CharacterLocomotionAnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"

void UIdleVariationVerificationComponent::Initialize(ATestLevelCharacter& character)
{
	_character = &character;
	_idle = character.FindComponentByClass<UIdleVariationComponent>();
	_montages = _idle->_montages;
	_origin = character.GetActorLocation();
	_origin.Z += 2000;
	TObjectPtr<AStaticMeshActor> const floor = GetWorld()->SpawnActor<AStaticMeshActor>(
		_origin - FVector(0, 0, character.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 50), FRotator::ZeroRotator);
	floor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
	floor->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	floor->SetActorScale3D(FVector(60, 60, 1));
	floor->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
	character.SetActorLocation(_origin + FVector(0, 0, 2), false, nullptr, ETeleportType::TeleportPhysics);
	_idle->_delay = 10000;
	_start = GetWorld()->GetTimeSeconds();
	FTimerManagerTimerParameters parameters;
	parameters.bLoop = true;
	parameters.bMaxOncePerFrame = true;
	GetWorld()->GetTimerManager().SetTimer(_timer, this, &UIdleVariationVerificationComponent::Update, 0.02F, parameters);
}

void UIdleVariationVerificationComponent::Record(bool const result, FString const& name)
{
	++_checks;
	_passed &= result;
	UE_LOG(LogTemp, Display, TEXT("대기 복귀 검사 %d 모션=%d %s: %s"), _checks, _index, *name, result ? TEXT("통과") : TEXT("실패"));
}

void UIdleVariationVerificationComponent::StartMovement()
{
	_character->SetVirtualMovementInput(FVector2D(1, 0));
	_start = GetWorld()->GetTimeSeconds();
}

void UIdleVariationVerificationComponent::StopMovement()
{
	_character->SetVirtualMovementInput(FVector2D::ZeroVector);
	_character->GetCharacterMovement()->StopMovementImmediately();
	_character->SetActorLocation(_origin, false, nullptr, ETeleportType::TeleportPhysics);
	_idle->NotifyActivity();
	_start = GetWorld()->GetTimeSeconds();
}

void UIdleVariationVerificationComponent::Update()
{
	if (!_montages.IsValidIndex(_index))
	{
		Finish();
		return;
	}
	TObjectPtr<UCharacterLocomotionAnimInstance> const animation = Cast<UCharacterLocomotionAnimInstance>(_character->GetMesh()->GetAnimInstance());
	auto const time = GetWorld()->GetTimeSeconds() - _start;
	TObjectPtr<UAnimMontage> const montage = _montages[_index];
	if (_phase == 0 && time > 3)
	{
		_idle->NotifyActivity();
		_idle->_montages = _montages;
		TArray<FName> const keys = {TEXT("One"), TEXT("Two"), TEXT("Three"), TEXT("Four"), TEXT("Five"), TEXT("Six")};
		_character->InjectInputForVerification(keys[_index], true, 1);
		_phase = 6;
		_start = GetWorld()->GetTimeSeconds();
	}
	else if (_phase == 6 && time > 0.4F)
	{
		TArray<FName> const keys = {TEXT("One"), TEXT("Two"), TEXT("Three"), TEXT("Four"), TEXT("Five"), TEXT("Six")};
		_character->InjectInputForVerification(keys[_index], false, 0);
		Record(_idle->IsPlaying() && _idle->GetLastIndex() == _index && animation->Montage_IsPlaying(montage), TEXT("숫자 키로 지정 동작 재생"));
		Record(!_idle->Play((_index + 1) % _montages.Num()), TEXT("재생 중 다른 대기 동작 차단"));
		_idle->NotifyActivity();
		_phase = 7;
		_start = GetWorld()->GetTimeSeconds();
	}
	else if (_phase == 7 && time > 0.4F)
	{
		_idle->_delay = 1;
		_idle->_montages = {montage};
		_character->SetCameraStateForVerification(0.5F, 180, 15);
		_phase = 1;
		_start = GetWorld()->GetTimeSeconds();
	}
	else if (_phase == 1 && _idle->IsPlaying() && animation->Montage_GetPosition(montage) > 0.7F)
	{
		Record(animation->GetSlotMontageGlobalWeight(TEXT("DefaultSlot")) > 0.9F, TEXT("대기 동작 실제 출력"));
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Screenshots/PlantedIdle%d.png"), _index), true, false);
		StartMovement();
		_phase = 2;
	}
	else if (_phase == 2 && time > 0.5F)
	{
		Record(!_idle->Play(0), TEXT("이동 중 대기 동작 차단"));
		Record(!animation->Montage_IsActive(montage) && animation->GetSlotMontageGlobalWeight(TEXT("DefaultSlot")) < 0.001F, TEXT("도중 취소 후 대기 자세 영향 제거"));
		Record(animation->_speed > 60 && animation->GetLocomotionState() == TEXT("GroundMovement"), TEXT("도중 취소 후 지상 이동 모션"));
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Screenshots/IdleCancelMove%d.png"), _index), true, false);
		StopMovement();
		_phase = 3;
	}
	else if (_phase == 3 && _idle->IsPlaying())
	{
		_leftFoot = _character->GetMesh()->GetSocketLocation(TEXT("LeftFoot"));
		_rightFoot = _character->GetMesh()->GetSocketLocation(TEXT("RightFoot"));
		_maximumFootDrift = 0;
		_phase = 4;
		_start = GetWorld()->GetTimeSeconds();
	}
	else if (_phase == 4 && time > montage->GetPlayLength() + 0.5F)
	{
		Record(!animation->Montage_IsActive(montage) && animation->GetSlotMontageGlobalWeight(TEXT("DefaultSlot")) < 0.001F, TEXT("동작 완료 후 자동 복귀"));
		Record(_maximumFootDrift < 1.0F, FString::Printf(TEXT("대기 동작의 양발 고정: 최대 이동 %.3fcm"), _maximumFootDrift));
		StartMovement();
		_phase = 5;
	}
	else if (_phase == 5 && time > 0.5F)
	{
		Record(animation->_speed > 60 && animation->GetLocomotionState() == TEXT("GroundMovement") && animation->GetSlotMontageGlobalWeight(TEXT("DefaultSlot")) < 0.001F, TEXT("동작 완료 후 지상 이동 모션"));
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Screenshots/IdleEndMove%d.png"), _index), true, false);
		StopMovement();
		_idle->_delay = 10000;
		++_index;
		_phase = 0;
	}
	if (_phase == 4)
	{
		_maximumFootDrift = FMath::Max(_maximumFootDrift, static_cast<float>(FMath::Max(
			FVector::Distance(_leftFoot, _character->GetMesh()->GetSocketLocation(TEXT("LeftFoot"))),
			FVector::Distance(_rightFoot, _character->GetMesh()->GetSocketLocation(TEXT("RightFoot"))))));
	}
	if (time > montage->GetPlayLength() + 8)
	{
		Record(false, TEXT("대기 복귀 시간 초과"));
		Finish();
	}
}

void UIdleVariationVerificationComponent::Finish()
{
	GetWorld()->GetTimerManager().ClearTimer(_timer);
	auto const report = FString::Printf(TEXT("{\"passed\":%s,\"checks\":%d,\"motions\":%d}"), _passed ? TEXT("true") : TEXT("false"), _checks, _montages.Num());
	FFileHelper::SaveStringToFile(report, *(FPaths::ProjectSavedDir() / TEXT("IdleReturnVerification.json")));
	UE_LOG(LogTemp, Display, TEXT("IDLE_RETURN_CHECK %s"), _passed ? TEXT("PASS") : TEXT("FAIL"));
	UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(), TEXT("quit"));
}
