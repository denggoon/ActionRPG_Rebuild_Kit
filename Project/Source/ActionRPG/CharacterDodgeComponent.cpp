#include "CharacterDodgeComponent.h"
#include "CharacterCombatComponent.h"
#include "CharacterGuardComponent.h"
#include "CombatHealthComponent.h"
#include "CharacterTargetingComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Engine/World.h"

UCharacterDodgeComponent::UCharacterDodgeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCharacterDodgeComponent::BeginPlay()
{
	Super::BeginPlay();
	_character = Cast<ACharacter>(GetOwner());
}

void UCharacterDodgeComponent::EndPlay(EEndPlayReason::Type const reason)
{
	FinishDodge();
	Super::EndPlay(reason);
}

bool UCharacterDodgeComponent::IsDodging() const
{
	if (!_active || !_character.IsValid())
	{
		return false;
	}
	TObjectPtr<UAnimInstance> const animation = _character->GetMesh()->GetAnimInstance();
	return IsValid(animation) && animation->Montage_IsPlaying(_montage);
}

bool UCharacterDodgeComponent::RequestDodge(FVector const direction, bool const moving)
{
	return BeginDodge(moving ? _movingMontage : _standingMontage, direction, false);
}

bool UCharacterDodgeComponent::IsInvulnerable() const
{
	return IsDodging() && (!_quickStep || (_elapsed >= _duration * _quickStepInvulnerableStart && _elapsed <= _duration * _quickStepInvulnerableEnd));
}

bool UCharacterDodgeComponent::RequestQuickStep(FVector2D const input)
{
	if (_active && !IsDodging())
	{
		FinishDodge();
	}
	if (!_character.IsValid() || GetWorld()->GetTimeSeconds() < _nextQuickStepTime)
	{
		return false;
	}
	auto const value = input.IsNearlyZero() ? FVector2D(-1, 0) : input;
	auto const vertical = FMath::Abs(value.X) >= FMath::Abs(value.Y);
	auto const index = vertical ? (value.X > 0 ? 0 : 1) : (value.Y > 0 ? 3 : 2);
	if (!_quickStepMontages.IsValidIndex(index))
	{
		return false;
	}
	TObjectPtr<UCharacterTargetingComponent> const targeting = _character->FindComponentByClass<UCharacterTargetingComponent>();
	auto const forward = IsValid(targeting) && targeting->IsLocked() ? targeting->GetForward() : _character->GetActorForwardVector().GetSafeNormal2D();
	auto const right = FVector::CrossProduct(FVector::UpVector, forward);
	auto const direction = vertical ? forward * FMath::Sign(value.X) : right * FMath::Sign(value.Y);
	if (!BeginDodge(_quickStepMontages[index], direction, true))
	{
		return false;
	}
	_character->SetActorRotation(forward.Rotation());
	return true;
}

bool UCharacterDodgeComponent::BeginDodge(TObjectPtr<UAnimMontage> const montage, FVector const direction, bool const quickStep)
{
	// 몽타주가 끝난 프레임의 새 입력도 이전 회피 상태를 정리한 뒤 검사한다.
	if (_active && !IsDodging())
	{
		FinishDodge();
	}
	if (_active || !_character.IsValid() || !_character->GetCharacterMovement()->IsMovingOnGround())
	{
		return false;
	}
	TObjectPtr<UCombatHealthComponent> const health = _character->FindComponentByClass<UCombatHealthComponent>();
	if (IsValid(health) && health->IsDefeated())
	{
		return false;
	}
	TObjectPtr<UAnimInstance> const animation = _character->GetMesh()->GetAnimInstance();
	if (!IsValid(montage) || !IsValid(animation))
	{
		return false;
	}
	TObjectPtr<UCharacterGuardComponent> const guard = _character->FindComponentByClass<UCharacterGuardComponent>();
	if (IsValid(guard))
	{
		guard->CancelGuard();
	}
	TObjectPtr<UCharacterCombatComponent> const combat = _character->FindComponentByClass<UCharacterCombatComponent>();
	if (IsValid(combat))
	{
		combat->SetAttackHeld(false);
		combat->CancelAttack();
	}
	_duration = animation->Montage_Play(montage);
	if (_duration <= 0)
	{
		return false;
	}
	_montage = montage;
	_active = true;
	_quickStep = quickStep;
	_movementReleased = false;
	_elapsed = 0;
	_direction = direction.GetSafeNormal2D();
	if (_direction.IsNearlyZero())
	{
		_direction = _character->GetActorForwardVector().GetSafeNormal2D();
	}
	if (!quickStep)
	{
		_character->SetActorRotation(_direction.Rotation());
	}
	_character->StopJumping();
	_character->ConsumeMovementInputVector();
	auto& movement = *_character->GetCharacterMovement();
	movement.StopMovementImmediately();
	_motion = MakeShared<FRootMotionSource_ConstantForce>();
	_motion->InstanceName = TEXT("DodgeMovement");
	_motion->AccumulateMode = ERootMotionAccumulateMode::Override;
	_motion->Priority = 600;
	_motion->Duration = -1;
	_motion->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
	_motion->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
	_motion->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
	_motionId = movement.ApplyRootMotionSource(_motion);
	auto& mesh = *_character->GetMesh();
	_originalPoseTickOption = static_cast<uint8>(mesh.VisibilityBasedAnimTickOption);
	_originalUpdateRateOptimization = mesh.bEnableUpdateRateOptimizations;
	mesh.VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	mesh.bEnableUpdateRateOptimizations = false;
	if (quickStep)
	{
		_onQuickStepStarted.Broadcast();
	}
	return true;
}

void UCharacterDodgeComponent::NotifyMovementInput(bool const moving)
{
	if (_quickStep)
	{
		return;
	}
	if (!IsDodging() || _elapsed < _duration * FMath::Clamp(_movementResumeFraction, _travelDurationFraction, 1.0F))
	{
		return;
	}
	if (!moving)
	{
		// 달리기 입력이 없으면 기립에서 끊어 제자리 발 구름 없이 Idle로 복귀한다.
		FinishDodge();
		return;
	}
	if (!_movementReleased)
	{
		// 모션은 끝까지 유지하되 고정된 구르기 이동 소스를 제거해 일반 이동을 허용한다.
		auto& movement = *_character->GetCharacterMovement();
		movement.RemoveRootMotionSourceByID(_motionId);
		movement.StopMovementImmediately();
		_motion.Reset();
		_motionId = 0;
		_movementReleased = true;
	}
}

void UCharacterDodgeComponent::UpdateDodge(float const deltaSeconds)
{
	if (!_active)
	{
		return;
	}
	if (!IsDodging() || !_character->GetCharacterMovement()->IsMovingOnGround() || _elapsed >= _duration)
	{
		FinishDodge();
		return;
	}
	// 누적 거리 차를 물리 속도로 전달해 낮은 프레임률에서도 같은 거리를 이동한다.
	auto const fraction = [](float const time)
	{
		auto const value = FMath::Clamp(time, 0.0F, 1.0F);
		return value - FMath::Sin(2.0F * PI * value) / (2.0F * PI);
	};
	auto const delta = FMath::Max(deltaSeconds, UE_SMALL_NUMBER);
	if (_movementReleased)
	{
		_elapsed = FMath::Min(_elapsed + delta, _duration);
		return;
	}
	// 총 거리는 보존하되 일어서는 후반 구간에서는 평면 이동을 끝낸다.
	auto const travelDuration = _duration * (_quickStep ? 0.7F : FMath::Clamp(_travelDurationFraction, 0.1F, 1.0F));
	auto const start = fraction(_elapsed / travelDuration);
	_elapsed = FMath::Min(_elapsed + delta, _duration);
	auto const end = fraction(_elapsed / travelDuration);
	_motion->Force = _direction * ((_quickStep ? _quickStepDistance : _distance) * (end - start) / delta);
	_character->ConsumeMovementInputVector();
}

void UCharacterDodgeComponent::FinishDodge()
{
	if (!_active)
	{
		return;
	}
	_active = false;
	if (_quickStep && IsValid(GetWorld()))
	{
		_nextQuickStepTime = GetWorld()->GetTimeSeconds() + _quickStepCooldown;
	}
	if (_character.IsValid())
	{
		auto& movement = *_character->GetCharacterMovement();
		if (_motionId != 0)
		{
			movement.RemoveRootMotionSourceByID(_motionId);
		}
		if (!_movementReleased)
		{
			movement.StopMovementImmediately();
		}
		auto& mesh = *_character->GetMesh();
		TObjectPtr<UAnimInstance> const animation = mesh.GetAnimInstance();
		if (IsValid(animation))
		{
			auto const moving = _movementReleased || !_character->GetLastMovementInputVector().IsNearlyZero();
			animation->Montage_Stop(moving ? 0.14F : 0.28F, _montage);
		}
		mesh.VisibilityBasedAnimTickOption = static_cast<EVisibilityBasedAnimTickOption>(_originalPoseTickOption);
		mesh.bEnableUpdateRateOptimizations = _originalUpdateRateOptimization;
	}
	_motion.Reset();
	_motionId = 0;
	_montage = nullptr;
	_movementReleased = false;
}
