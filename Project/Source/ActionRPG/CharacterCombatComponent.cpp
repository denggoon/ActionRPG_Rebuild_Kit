#include "CharacterCombatComponent.h"
#include "CharacterAttackSet.h"
#include "WeaponPresentationComponent.h"
#include "CombatHitDetectionComponent.h"
#include "CharacterDodgeComponent.h"
#include "CharacterGuardComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Engine/World.h"

namespace
{
	float AttackPlayRate(float const progress, FCharacterAttackStage const& settings)
	{
		auto const ease = [](float const value)
		{
			auto const fraction = FMath::Clamp(value, 0.0F, 1.0F);
			return fraction * fraction * (3.0F - 2.0F * fraction);
		};
		auto const swing = ease((progress - settings._trailStart + 0.05F) / 0.1F);
		auto const recovery = ease((progress - settings._trailEnd + 0.05F) / 0.1F);
		return FMath::Max(0.1F, FMath::Lerp(FMath::Lerp(settings._windupPlayRate, settings._swingPlayRate, swing), settings._recoveryPlayRate, recovery));
	}

	float AdvanceFraction(float const progress, FCharacterAttackStage const& settings)
	{
		auto const window = FMath::Max(settings._advanceEnd - settings._advanceStart, 0.01F);
		auto const fraction = FMath::Clamp((progress - settings._advanceStart) / window, 0.0F, 1.0F);
		// sin² 속도 곡선의 누적 거리다. 긴 프레임도 시작과 끝의 차이만큼만 전진한다.
		return fraction - FMath::Sin(2.0F * PI * fraction) / (2.0F * PI);
	}
}

UCharacterCombatComponent::UCharacterCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCharacterCombatComponent::BeginPlay()
{
	Super::BeginPlay();
	_character = Cast<ACharacter>(GetOwner());
	if (_character.IsValid() && IsValid(_attackSet))
	{
		TObjectPtr<UCharacterMovementComponent> const movement = _character->GetCharacterMovement();
		// 입력과 전진 거리 계산을 물리 이동보다 먼저 실행해 같은 프레임의 시간을 사용한다.
		_character->PrimaryActorTick.RemovePrerequisite(movement, movement->PrimaryComponentTick);
		movement->PrimaryComponentTick.AddPrerequisite(_character.Get(), _character->PrimaryActorTick);
		_presentation = NewObject<UWeaponPresentationComponent>(_character.Get());
		_character->AddInstanceComponent(_presentation);
		_presentation->RegisterComponent();
		_presentation->Initialize(*_character, *_attackSet);
	}
}

bool UCharacterCombatComponent::RequestAttack()
{
	TObjectPtr<UCharacterGuardComponent> const guard = GetOwner()->FindComponentByClass<UCharacterGuardComponent>();
	if (IsValid(guard) && guard->OwnsAttackInput())
	{
		return guard->RequestKick();
	}
	TObjectPtr<UCharacterDodgeComponent> const dodge = GetOwner()->FindComponentByClass<UCharacterDodgeComponent>();
	if (IsValid(dodge) && dodge->IsDodging())
	{
		return false;
	}
	if (!_character.IsValid() || !IsValid(_attackSet))
	{
		return false;
	}
	auto const now = GetWorld()->GetTimeSeconds();
	if (now - _lastInputTime < 0.1F)
	{
		return false;
	}
	_lastInputTime = now;
	if (_airPhase != EAirAttackPhase::None)
	{
		return false;
	}
	if (_character->GetCharacterMovement()->IsFalling())
	{
		return !IsAttacking() && StartAirAttack();
	}
	if (IsAttacking())
	{
		_queuedNext = !_attackSet->_stages.IsEmpty();
		return _queuedNext;
	}
	return StartStage(0);
}

bool UCharacterCombatComponent::PlayAirMontage(UAnimMontage& montage)
{
	TObjectPtr<UAnimInstance> const animation = _character->GetMesh()->GetAnimInstance();
	if (!IsValid(animation) || animation->Montage_Play(&montage) <= 0.0F)
	{
		return false;
	}
	_montage = &montage;
	_progress = 0.0F;
	return true;
}

bool UCharacterCombatComponent::StartAirAttack()
{
	if (!IsValid(_attackSet->_airRaiseMontage) || !IsValid(_attackSet->_airStrikeMontage) || !IsValid(_attackSet->_airHoldMontage) ||
		!PlayAirMontage(*_attackSet->_airRaiseMontage))
	{
		return false;
	}
	_airPhase = EAirAttackPhase::Raising;
	SetAttackPoseEvaluation(true);
	++_attackSerial;
	_airHasLanded = false;
	_stage = -1;
	_queuedNext = false;
	_character->StopJumping();
	_character->ConsumeMovementInputVector();
	auto& movement = *_character->GetCharacterMovement();
	movement.StopMovementImmediately();
	// 수평 이동만 잠그고 수직 이동은 중력으로 처리해 준비 중에도 공중에 정지하지 않는다.
	_airOriginalGravityScale = movement.GravityScale;
	_airGravityModified = true;
	auto const gravity = FMath::Max(FMath::Abs(GetWorld()->GetGravityZ()), 1.0F);
	_airGravityScale = FMath::Square(_attackSet->_airLiftSpeed) / (2.0F * FMath::Max(_attackSet->_airLiftHeight, 1.0F) * gravity);
	movement.GravityScale = _airGravityScale;
	movement.Velocity = FVector(0.0F, 0.0F, _attackSet->_airLiftSpeed);
	_advanceSource = MakeShared<FRootMotionSource_ConstantForce>();
	_advanceSource->InstanceName = TEXT("AirSlamMotion");
	_advanceSource->AccumulateMode = ERootMotionAccumulateMode::Override;
	_advanceSource->Priority = 500;
	_advanceSource->Duration = -1.0F;
	_advanceSource->Force = FVector::ZeroVector;
	_advanceSource->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
	_advanceSource->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
	_advanceSource->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
	_advanceSourceId = movement.ApplyRootMotionSource(_advanceSource);
	_weaponShown = true;
	if (IsValid(_presentation))
	{
		_presentation->Summon();
		_presentation->SetSwingActive(false);
	}
	return true;
}

void UCharacterCombatComponent::UpdateAirAttack()
{
	TObjectPtr<UAnimInstance> const animation = _character->GetMesh()->GetAnimInstance();
	if (!IsValid(animation) || !IsValid(_montage))
	{
		CancelAttack();
		return;
	}
	_progress = FMath::Clamp(animation->Montage_GetPosition(_montage) / _montage->GetPlayLength(), 0.0F, 1.0F);
	auto& movement = *_character->GetCharacterMovement();
	if (!_airHasLanded && !movement.IsFalling())
	{
		_airHasLanded = true;
		if (IsValid(_presentation))
		{
			_presentation->PlayGroundImpact(1.15F);
			FVector point;
			TObjectPtr<UCombatHitDetectionComponent> const hits = _character->FindComponentByClass<UCombatHitDetectionComponent>();
			if (IsValid(hits) && _presentation->GetGroundImpactPoint(point))
			{
				hits->QueueGroundImpact(point);
			}
		}
		movement.RemoveRootMotionSourceByID(_advanceSourceId);
		_advanceSourceId = 0;
		_advanceSource.Reset();
		movement.GravityScale = _airOriginalGravityScale;
		_airGravityModified = false;
		movement.StopMovementImmediately();
	}
	if (IsValid(_presentation))
	{
		_presentation->SetSwingActive(_airPhase == EAirAttackPhase::Striking && _progress >= 0.35F && _progress < 0.98F);
	}
	if (!_airHasLanded && _airPhase == EAirAttackPhase::Striking)
	{
		// 검이 내려오는 후반으로 갈수록 낙하를 가속한다.
		movement.GravityScale = _airGravityScale * (1.0F + 2.0F * FMath::Square(_progress));
	}
	if (_airPhase == EAirAttackPhase::Raising && _progress >= 0.985F)
	{
		if (!PlayAirMontage(*_attackSet->_airStrikeMontage))
		{
			CancelAttack();
			return;
		}
		_airPhase = EAirAttackPhase::Striking;
	}
	else if (_airPhase == EAirAttackPhase::Striking && _progress >= 0.985F)
	{
		if (!PlayAirMontage(*_attackSet->_airHoldMontage))
		{
			CancelAttack();
			return;
		}
		_airPhase = EAirAttackPhase::Descending;
		if (_advanceSource.IsValid())
		{
			_advanceSource->Settings.UnSetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
			_advanceSource->Force = FVector(0.0F, 0.0F, -_attackSet->_airDiveSpeed);
		}
	}
	else if (_airPhase == EAirAttackPhase::Descending && !movement.IsFalling())
	{
		movement.StopMovementImmediately();
		_airLandingTime = GetWorld()->GetTimeSeconds();
		_airPhase = EAirAttackPhase::LandingRecovery;
	}
	else if (_airPhase == EAirAttackPhase::LandingRecovery && GetWorld()->GetTimeSeconds() - _airLandingTime >= _attackSet->_airRecoveryDuration)
	{
		CancelAttack();
	}
}

bool UCharacterCombatComponent::StartStage(int32 const index)
{
	if (!_character.IsValid() || !IsValid(_attackSet) || !_attackSet->_stages.IsValidIndex(index))
	{
		return false;
	}
	TObjectPtr<UAnimInstance> const animation = _character->GetMesh()->GetAnimInstance();
	auto const montage = _attackSet->_stages[index]._montage;
	auto const initialRate = AttackPlayRate(0.0F, _attackSet->_stages[index]);
	if (!IsValid(animation) || !IsValid(montage) || animation->Montage_Play(montage, initialRate) <= 0.0F)
	{
		CancelAttack();
		return false;
	}
	auto& movement = *_character->GetCharacterMovement();
	if (_advanceSourceId != 0)
	{
		movement.RemoveRootMotionSourceByID(_advanceSourceId);
	}
	_advanceSourceId = 0;
	_advanceSource.Reset();
	movement.StopMovementImmediately();
	_character->ConsumeMovementInputVector();
	_stage = index;
	if (index == 0)
	{
		++_comboCycle;
	}
	SetAttackPoseEvaluation(true);
	++_attackSerial;
	if (IsValid(_presentation))
	{
		_presentation->SetSwingActive(false);
	}
	_montage = montage;
	_progress = 0.0F;
	_advanceAnimationTime = 0.0F;
	_queuedNext = false;
	// 3타에서 다시 1타로 이어져도 기존 무기를 유지한다.
	_weaponShown = _weaponShown && IsValid(_presentation);
	auto const& settings = _attackSet->_stages[index];
	auto const window = settings._advanceEnd - settings._advanceStart;
	if (settings._advanceDistance > 0.0F && window > UE_SMALL_NUMBER)
	{
		// CharacterMovement가 충돌·경사·발판을 처리하면서 동작의 전진만 적용한다.
		_advanceSource = MakeShared<FRootMotionSource_ConstantForce>();
		_advanceSource->InstanceName = TEXT("AttackAdvance");
		_advanceSource->AccumulateMode = ERootMotionAccumulateMode::Override;
		_advanceSource->Priority = 500;
		// 가변 속도 몽타주가 끝날 때 공격 제어에서 이동 소스를 제거한다.
		_advanceSource->Duration = -1.0F;
		_advanceSource->Force = FVector::ZeroVector;
		_advanceSource->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
		_advanceSource->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
		_advanceSource->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
		_advanceSourceId = movement.ApplyRootMotionSource(_advanceSource);
	}
	return true;
}

void UCharacterCombatComponent::UpdateCombat()
{
	if (!IsAttacking() || !_character.IsValid())
	{
		if (_attackHeld && _character.IsValid())
		{
			RequestAttack();
		}
		return;
	}
	if (_airPhase != EAirAttackPhase::None)
	{
		UpdateAirAttack();
		return;
	}
	TObjectPtr<UAnimInstance> const animation = _character->GetMesh()->GetAnimInstance();
	if (!IsValid(animation) || !IsValid(_montage))
	{
		CancelAttack();
		return;
	}
	_progress = FMath::Clamp(animation->Montage_GetPosition(_montage) / _montage->GetPlayLength(), 0.0F, 1.0F);
	auto const& effectSettings = _attackSet->_stages[_stage];
	auto const playRate = AttackPlayRate(_progress, effectSettings);
	animation->Montage_SetPlayRate(_montage, playRate);
	if (IsValid(_presentation))
	{
		_presentation->SetSwingActive(_weaponShown && _progress >= effectSettings._trailStart && _progress <= effectSettings._trailEnd);
	}
	if (!_weaponShown && _progress >= _attackSet->_stages[_stage]._weaponAppearAt)
	{
		_weaponShown = true;
		if (IsValid(_presentation))
		{
			_presentation->Summon();
		}
	}
	if (_advanceSource.IsValid())
	{
		auto const& settings = _attackSet->_stages[_stage];
		auto const delta = FMath::Max(GetWorld()->GetDeltaSeconds(), UE_SMALL_NUMBER);
		auto const duration = _montage->GetPlayLength();
		auto const start = _advanceAnimationTime / duration;
		_advanceAnimationTime += delta * playRate;
		auto const end = _advanceAnimationTime / duration;
		auto const distance = settings._advanceDistance * (AdvanceFraction(end, settings) - AdvanceFraction(start, settings));
		// 입력에 따른 선회는 허용하고 전진 방향도 현재 바라보는 방향을 따른다.
		_advanceSource->Force = _character->GetActorForwardVector() * distance / delta;
	}
	if (_progress >= 0.985F || !animation->Montage_IsPlaying(_montage))
	{
		if ((_queuedNext || _attackHeld) && !_attackSet->_stages.IsEmpty())
		{
			StartStage((_stage + 1) % _attackSet->_stages.Num());
		}
		else
		{
			CancelAttack();
		}
	}
}

void UCharacterCombatComponent::NotifyMovementInput(bool const moving)
{
	if (moving && _airPhase == EAirAttackPhase::None && _stage >= 0 && !_queuedNext && !_attackHeld && _progress >= _attackSet->_stages[_stage]._movementCancelStart)
	{
		CancelAttack();
	}
}

void UCharacterCombatComponent::CancelAttack()
{
	if (_character.IsValid())
	{
		auto& movement = *_character->GetCharacterMovement();
		if (_airGravityModified)
		{
			movement.GravityScale = _airOriginalGravityScale;
			_airGravityModified = false;
		}
		if (_advanceSourceId != 0)
		{
			movement.RemoveRootMotionSourceByID(_advanceSourceId);
		}
		movement.StopMovementImmediately();
		TObjectPtr<UAnimInstance> const animation = _character->GetMesh()->GetAnimInstance();
		if (IsValid(animation) && IsValid(_montage))
		{
			animation->Montage_Stop(0.30F, _montage);
		}
	}
	if (IsValid(_presentation) && _weaponShown)
	{
		_presentation->Dismiss();
	}
	_stage = -1;
	_airPhase = EAirAttackPhase::None;
	_progress = 0.0F;
	_queuedNext = false;
	_weaponShown = false;
	_montage = nullptr;
	_advanceSourceId = 0;
	_advanceSource.Reset();
	SetAttackPoseEvaluation(false);
}

void UCharacterCombatComponent::SetAttackPoseEvaluation(bool const active)
{
	if (!_character.IsValid() || active == _attackPoseEvaluation)
	{
		return;
	}
	auto& mesh = *_character->GetMesh();
	if (active)
	{
		_originalPoseTickOption = static_cast<uint8>(mesh.VisibilityBasedAnimTickOption);
		_originalUpdateRateOptimization = mesh.bEnableUpdateRateOptimizations;
		// 화면 밖에서도 타격에 필요한 본 위치를 갱신하고, 공격 종료 후 원래 설정으로 복구한다.
		mesh.VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		mesh.bEnableUpdateRateOptimizations = false;
	}
	else
	{
		mesh.VisibilityBasedAnimTickOption = static_cast<EVisibilityBasedAnimTickOption>(_originalPoseTickOption);
		mesh.bEnableUpdateRateOptimizations = _originalUpdateRateOptimization;
	}
	_attackPoseEvaluation = active;
}

float UCharacterCombatComponent::GetWeaponVisibility() const
{
	return IsValid(_presentation) ? _presentation->GetVisibilityAmount() : 0.0F;
}
