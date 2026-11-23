#include "CharacterLocomotionAnimInstance.h"
#include "CharacterTargetingComponent.h"
#include "CharacterGuardComponent.h"
#include "WeaponGripCalibration.h"
#include "WaterInteractionComponent.h"
#include "WadingMovementComponent.h"
#include "WeatherPresentationComponent.h"
#include "TimeOfDayController.h"
#include "EngineUtils.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/SkeletalMeshComponent.h"

void UCharacterLocomotionAnimInstance::AnimNotify_WaterAction()
{
    QueueWaterFoot(2);
}
void UCharacterLocomotionAnimInstance::AnimNotify_WaterFootLeft()
{
    QueueWaterFoot(0);
}
void UCharacterLocomotionAnimInstance::AnimNotify_WaterFootRight()
{
    QueueWaterFoot(1);
}
void UCharacterLocomotionAnimInstance::QueueWaterFoot(int32 const side)
{
    if (!_waterContact.IsValid())
    {
        for (TActorIterator<ATimeOfDayController> controller(GetWorld());controller;++controller)
        {
            if (IsValid(controller->_weather))
            {
                _waterContact = controller->_weather->GetWaterInteraction();
                break;
            }
        }
    }
    TObjectPtr<APlayerController> const player = GetWorld()->GetFirstPlayerController();
    if (_waterContact.IsValid() && IsValid(player) && TryGetPawnOwner()==player->GetPawn())
    {
        if (side==2)
        {
            _waterContact->QueueActionContact();
        }
        else
        {
            _waterContact->QueueFootContact(side);
        }
    }
}

FName UCharacterLocomotionAnimInstance::GetLocomotionState() const
{
	// 출력에 노드가 추가되면 컴파일된 노드 번호가 바뀌므로 이름으로 찾아 조회한다.
	auto const machineIndex = GetStateMachineIndex(TEXT("이동과 점프"));
	if (machineIndex == INDEX_NONE)
	{
		return NAME_None;
	}
	return GetCurrentStateName(machineIndex);
}

void UCharacterLocomotionAnimInstance::NativeUpdateAnimation(float const deltaSeconds)
{
	Super::NativeUpdateAnimation(deltaSeconds);
	TObjectPtr<ACharacter> const character = Cast<ACharacter>(TryGetPawnOwner());
	if (!IsValid(character))
	{
		return;
	}
	auto const velocity = character->GetVelocity();
	_speed = velocity.Size2D();
	TObjectPtr<UCharacterTargetingComponent> const targeting = character->FindComponentByClass<UCharacterTargetingComponent>();
	_targeting = IsValid(targeting) && targeting->IsLocked();
	auto const visualScale = FMath::Max(character->GetMesh()->GetComponentScale().GetAbsMax(), UE_SMALL_NUMBER);
	_strideSpeed = _speed / visualScale;
	_forwardSpeed = FVector::DotProduct(velocity, character->GetActorForwardVector()) / visualScale;
	_rightSpeed = FVector::DotProduct(velocity, character->GetActorRightVector()) / visualScale;
	TObjectPtr<UCharacterGuardComponent> const guard = character->FindComponentByClass<UCharacterGuardComponent>();
	_guarding = IsValid(guard) && guard->IsGuarding();
	_guardGripAlpha = FMath::FInterpConstantTo(_guardGripAlpha, IsValid(guard) && guard->LocksFacing() ? 1.0F : 0.0F, deltaSeconds, 10.0F);
	character->GetMesh()->SetMorphTarget(WeaponGripCalibration::MorphName, _guardGripAlpha);
	_guardHolding = IsValid(guard) && guard->IsHoldingPose();
	_guardTime = IsValid(guard) ? guard->GetEntryTime() : 0;
	auto const guardSpeed = IsValid(guard) ? FMath::Max(guard->GetMovementSpeed(), 1.0F) : 105.0F;
	_guardForward = FMath::Clamp(_forwardSpeed / guardSpeed, -1.0F, 1.0F);
	_guardRight = FMath::Clamp(FMath::Abs(_rightSpeed) / guardSpeed, 0.0F, 1.0F);
	_guardMirror = _rightSpeed < -1.0F;
	_guardPlayRate = _speed < 1 ? 1.0F : FMath::Clamp(_strideSpeed / guardSpeed, .25F, 1.2F);
	// 커진 체격에 맞는 이동 속도를 원본 보폭 단위로 바꿔 모션을 선택한다.
	TObjectPtr<UWadingMovementComponent> const wading = character->FindComponentByClass<UWadingMovementComponent>();
	_movementPlayRate = IsValid(wading) && wading->IsSubmerged() ? FMath::Clamp(_strideSpeed / 150.0F,.65F,1.2F) : FMath::Max(1.0F, _strideSpeed / 450.0F);
	_verticalSpeed = velocity.Z;
	_inAir = character->GetCharacterMovement()->IsFalling();
	_grounded = !_inAir;
	// 착지 후 이동이 시작되면 착지 클립이 끝나기 전에 이동 모션으로 전환한다.
	_resumeGroundMovement = _grounded && _speed > 5.0F;
	auto const jumpCount = character->JumpCurrentCount;
	// 첫 도약과 2단 점프를 구분해 공중에서도 도약 상태에 재진입한다.
	_jumpTriggered = _inAir && _verticalSpeed > 0.0F &&
		(!_previousInAir || jumpCount > _previousJumpCount);
	_previousJumpCount = jumpCount;
	_previousInAir = _inAir;

	// 순간이동 후 머리카락과 옷자락이 튀지 않도록 물리를 초기화한다.
	auto const location = character->GetActorLocation();
	if (_secondaryLocationInitialized && FVector::DistSquared(location, _previousSecondaryLocation) > FMath::Square(300.0F))
	{
		ResetDynamics(ETeleportType::ResetPhysics);
	}
	_previousSecondaryLocation = location;
	_secondaryLocationInitialized = true;
	float distanceAlpha = 1.0F;
	TObjectPtr<APlayerController> const viewer = character->GetWorld()->GetFirstPlayerController();
	if (IsValid(viewer))
	{
		FVector viewLocation;
		FRotator viewRotation;
		viewer->GetPlayerViewPoint(viewLocation, viewRotation);
		auto const distance = FVector::Distance(viewLocation, location);
		distanceAlpha = FMath::Clamp(static_cast<float>((4000.0 - distance) / 500.0), 0.0F, 1.0F);
	}
	// 동작 후 충돌에 걸린 옷자락이 남지 않도록, 정지 상태에서 물리를 초기화하고 블렌딩한다.
	bool const moving = _speed > 5.0F || _inAir || IsAnyMontagePlaying();
	if (moving)
	{
		_secondaryIdleTime = 0.0F;
		_secondaryRecoveryTime = -1.0F;
		_secondaryNeedsRecovery = true;
		_secondaryRecoveryReset = false;
	}
	else
	{
		_secondaryIdleTime += deltaSeconds;
		if (_secondaryNeedsRecovery && _secondaryIdleTime >= 0.35F && _secondaryRecoveryTime < 0.0F)
		{
			_secondaryRecoveryTime = 0.0F;
		}
	}
	float recoveryAlpha = 1.0F;
	if (_secondaryRecoveryTime >= 0.0F)
	{
		constexpr float fadeOutTime = 0.15F;
		constexpr float fadeInTime = 0.35F;
		_secondaryRecoveryTime += deltaSeconds;
		if (_secondaryRecoveryTime >= fadeOutTime && !_secondaryRecoveryReset)
		{
			ResetDynamics(ETeleportType::ResetPhysics);
			_secondaryRecoveryReset = true;
			_secondaryRecoveryTime = fadeOutTime;
		}
		recoveryAlpha = _secondaryRecoveryTime <= fadeOutTime
			? 1.0F - _secondaryRecoveryTime / fadeOutTime
			: FMath::Clamp((_secondaryRecoveryTime - fadeOutTime) / fadeInTime, 0.0F, 1.0F);
		if (_secondaryRecoveryTime >= fadeOutTime + fadeInTime)
		{
			_secondaryNeedsRecovery = false;
			_secondaryRecoveryTime = -1.0F;
		}
	}
	_secondaryMotionAlpha = distanceAlpha * recoveryAlpha;
	auto const time = character->GetWorld()->GetTimeSeconds();
	_secondaryWindForce = FVector(0.65F + 0.45F * FMath::Sin(time * 1.1F),
		0.35F * FMath::Sin(time * 0.73F + 1.7F), 0.0F);
}
