#include "CharacterGuardComponent.h"
#include "CharacterGuardSettings.h"
#include "CharacterCombatComponent.h"
#include "CharacterDodgeComponent.h"
#include "CombatHealthComponent.h"
#include "WeaponPresentationComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Misc/CoreDelegates.h"

namespace
{
	float KickPlayRate(float const progress, FGuardKickStage const& stage, bool const chained)
	{
		auto const ease = [](float const value)
		{
			auto const t = FMath::Clamp(value, 0.0F, 1.0F);
			return t * t * (3.0F - 2.0F * t);
		};
		auto const windup = chained ? stage._chainedWindupPlayRate : stage._windupPlayRate;
		auto const swing = ease((progress - stage._hitStart + .05F) / .1F);
		auto const recovery = ease((progress - stage._hitEnd + .05F) / .1F);
		auto const base = FMath::Clamp(FMath::Lerp(FMath::Lerp(windup, stage._swingPlayRate, swing), stage._recoveryPlayRate, recovery), .1F, 6.0F);
		auto const width = FMath::Clamp(stage._extensionHalfWidth, .01F, .15F);
		auto const distance = (progress - stage._extensionCenter) / width;
		if (stage._extensionExtraSeconds <= 0 || FMath::Abs(distance) >= 1 || !IsValid(stage._montage))
		{
			return base;
		}
		// 코사인 창의 면적으로 추가 시간을 정규화해 정지 없이 강조한다.
		auto const weight = .5F + .5F * FMath::Cos(PI * distance);
		auto const length = FMath::Max(stage._montage->GetPlayLength(), .01F);
		return base / (1 + FMath::Clamp(stage._extensionExtraSeconds, 0.0F, .3F) * base * weight / (length * width));
	}

	float FrameKickPlayRate(float const progress, FGuardKickStage const& stage, bool const chained, float const delta)
	{
		if (stage._extensionExtraSeconds <= 0 || delta <= UE_SMALL_NUMBER || !IsValid(stage._montage))
		{
			return KickPlayRate(progress, stage, chained);
		}
		auto const length = FMath::Max(stage._montage->GetPlayLength(), .01F);
		auto const steps = FMath::Clamp(FMath::CeilToInt(delta * 480), 1, 240);
		auto const step = delta / steps / length;
		auto position = progress;
		// 낮은 프레임에서도 짧은 강조 구간을 한 번에 건너뛰지 않는다.
		for (int32 index = 0; index < steps; ++index)
		{
			auto const midpoint = position + KickPlayRate(position, stage, chained) * step * .5F;
			position += KickPlayRate(midpoint, stage, chained) * step;
		}
		return (position - progress) * length / delta;
	}
}

UCharacterGuardComponent::UCharacterGuardComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCharacterGuardComponent::BeginPlay()
{
	Super::BeginPlay();
	_character = Cast<ACharacter>(GetOwner());
	_deactivateHandle = FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this, &UCharacterGuardComponent::CancelGuard);
}

void UCharacterGuardComponent::EndPlay(EEndPlayReason::Type const reason)
{
	FCoreDelegates::ApplicationWillDeactivateDelegate.Remove(_deactivateHandle);
	CancelGuard();
	Super::EndPlay(reason);
}

void UCharacterGuardComponent::SetWeapon(bool const visible)
{
	TObjectPtr<UCharacterCombatComponent> const combat = GetOwner()->FindComponentByClass<UCharacterCombatComponent>();
	if (IsValid(combat) && IsValid(combat->GetPresentation()))
	{
		auto const weapon = combat->GetPresentation();
		weapon->SetSwingActive(false);
		if (visible)
		{
			weapon->Summon();
		}
		else
		{
			weapon->Dismiss();
		}
	}
}

bool UCharacterGuardComponent::BeginGuard()
{
	if (!_character.IsValid() || !IsValid(_settings) || _consumeGuard || LocksFacing() || !_character->GetCharacterMovement()->IsMovingOnGround())
	{
		return false;
	}
	TObjectPtr<UCharacterDodgeComponent> const dodge = GetOwner()->FindComponentByClass<UCharacterDodgeComponent>();
	TObjectPtr<UCombatHealthComponent> const health = GetOwner()->FindComponentByClass<UCombatHealthComponent>();
	TObjectPtr<UCharacterCombatComponent> const combat = GetOwner()->FindComponentByClass<UCharacterCombatComponent>();
	if ((IsValid(dodge) && dodge->IsDodging()) || (IsValid(health) && health->IsDefeated()) || (IsValid(combat) && combat->IsAttacking()))
	{
		return false;
	}
	_facingYaw = _character->GetActorRotation().Yaw;
	_elapsed = 0;
	_guarding = true;
	SetWeapon(true);
	return true;
}

bool UCharacterGuardComponent::IsHoldingPose() const
{
	return IsValid(_settings) && _elapsed >= _settings->_entryDuration;
}

float UCharacterGuardComponent::GetMovementSpeed() const
{
	return IsValid(_settings) ? _settings->_movementSpeed : 105.0F;
}

void UCharacterGuardComponent::CancelGuard()
{
	if (_character.IsValid() && IsValid(_montage))
	{
		TObjectPtr<UAnimInstance> const animation = _character->GetMesh()->GetAnimInstance();
		if (IsValid(animation))
		{
			animation->Montage_Stop(.15F, _montage);
		}
	}
	if (LocksFacing())
	{
		_consumeGuard = true;
		_consumeAttack = true;
		SetWeapon(false);
	}
	if (IsKicking())
	{
		TObjectPtr<UCharacterCombatComponent> const combat = GetOwner()->FindComponentByClass<UCharacterCombatComponent>();
		if (IsValid(combat))
		{
			combat->SetAttackPoseEvaluation(false);
		}
	}
	_guarding = false;
	_kick = -1;
	_montage = nullptr;
	_queued = false;
	_hitTargets.Reset();
}

bool UCharacterGuardComponent::RequestKick()
{
	if (IsKicking())
	{
		auto const& stage = _settings->_kicks[_kick];
		if (_kick == 0 && _kickProgress >= stage._queueStart && _kickProgress <= stage._queueEnd)
		{
			_queued = true;
			return true;
		}
		return false;
	}
	return _guarding && StartKick(0);
}

bool UCharacterGuardComponent::StartKick(int32 const stage)
{
	if (!_character.IsValid() || !IsValid(_settings) || !_settings->_kicks.IsValidIndex(stage))
	{
		return false;
	}
	TObjectPtr<UAnimInstance> const animation = _character->GetMesh()->GetAnimInstance();
	auto const montage = _settings->_kicks[stage]._montage;
	if (!IsValid(animation) || !IsValid(montage) || animation->Montage_Play(montage, FrameKickPlayRate(0, _settings->_kicks[stage], stage > 0, GetWorld()->GetDeltaSeconds())) <= 0)
	{
		return false;
	}
	TObjectPtr<UCharacterCombatComponent> const combat = GetOwner()->FindComponentByClass<UCharacterCombatComponent>();
	if (IsValid(combat))
	{
		combat->SetAttackPoseEvaluation(true);
	}
	_guarding = false;
	_consumeGuard = true;
	_consumeAttack = true;
	_kick = stage;
	_montage = montage;
	_kickProgress = 0;
	_previousKickProgress = 0;
	_queued = false;
	_footInitialized = false;
	_hitTargets.Reset();
	++_serial;
	_character->GetCharacterMovement()->StopMovementImmediately();
	return true;
}

void UCharacterGuardComponent::FinishKick()
{
	TObjectPtr<UCharacterCombatComponent> const combat = GetOwner()->FindComponentByClass<UCharacterCombatComponent>();
	if (IsValid(combat))
	{
		combat->SetAttackPoseEvaluation(false);
	}
	if (_character.IsValid() && IsValid(_montage))
	{
		TObjectPtr<UAnimInstance> const animation = _character->GetMesh()->GetAnimInstance();
		if (IsValid(animation))
		{
			animation->Montage_Stop(.18F, _montage);
		}
	}
	_kick = -1;
	_montage = nullptr;
	_queued = false;
	_hitTargets.Reset();
	SetWeapon(false);
}

void UCharacterGuardComponent::UpdateGuard(float const deltaSeconds, bool const held, bool const blocked)
{
	if (!_character.IsValid())
	{
		return;
	}
	if (!held)
	{
		_consumeGuard = false;
	}
	TObjectPtr<UCharacterCombatComponent> const combat = GetOwner()->FindComponentByClass<UCharacterCombatComponent>();
	auto const attackHeld = IsValid(combat) && combat->IsAttackHeld();
	if (!attackHeld && !IsKicking())
	{
		_consumeAttack = false;
	}
	TObjectPtr<UCombatHealthComponent> const health = GetOwner()->FindComponentByClass<UCombatHealthComponent>();
	TObjectPtr<UCharacterDodgeComponent> const dodge = GetOwner()->FindComponentByClass<UCharacterDodgeComponent>();
	if (blocked || !_character->GetCharacterMovement()->IsMovingOnGround() || (IsValid(health) && health->IsDefeated()) || (IsValid(dodge) && dodge->IsDodging()))
	{
		CancelGuard();
		return;
	}
	if (_guarding && !held)
	{
		CancelGuard();
		_consumeGuard = false;
	}
	if (_guarding)
	{
		_elapsed += FMath::Max(0.0F, deltaSeconds);
	}
	if (LocksFacing())
	{
		_character->SetActorRotation(FRotator(0, _facingYaw, 0));
	}
	if (!IsKicking())
	{
		return;
	}
	TObjectPtr<UAnimInstance> const animation = _character->GetMesh()->GetAnimInstance();
	if (!IsValid(animation))
	{
		CancelGuard();
		return;
	}
	_previousKickProgress = _kickProgress;
	_kickProgress = animation->Montage_GetPosition(_montage) / FMath::Max(_montage->GetPlayLength(), .01F);
	auto const& stage = _settings->_kicks[_kick];
	animation->Montage_SetPlayRate(_montage, FrameKickPlayRate(_kickProgress, stage, _kick > 0, FMath::Max(deltaSeconds, 0.0F)));
	if (attackHeld && _kick == 0 && _kickProgress >= stage._queueStart && _kickProgress <= stage._queueEnd)
	{
		_queued = true;
	}
	UpdateFootHits();
	// 1타의 판정은 마친 뒤 남은 회복만 줄인다. 원본의 2타 준비 자세는 빠르게 재생한다.
	auto const chainAt = FMath::Clamp(FMath::Max(stage._chainAt, stage._hitEnd), 0.0F, .985F);
	if (_kick == 0 && _queued && _kickProgress >= chainAt && StartKick(1))
	{
		return;
	}
	if (!animation->Montage_IsPlaying(_montage) || _kickProgress >= .985F)
	{
		if (_kick == 0 && _queued && StartKick(1))
		{
			return;
		}
		FinishKick();
	}
}

void UCharacterGuardComponent::UpdateFootHits()
{
	auto const& stage = _settings->_kicks[_kick];
	auto const foot = _character->GetMesh()->GetSocketLocation(stage._foot);
	if (_footInitialized && _kickProgress >= stage._hitStart && _previousKickProgress <= stage._hitEnd)
	{
		TArray<FHitResult> hits;
		FCollisionQueryParams query(SCENE_QUERY_STAT(GuardKick), false, _character.Get());
		FCollisionObjectQueryParams objects;
		objects.AddObjectTypesToQuery(ECC_Pawn);
		objects.AddObjectTypesToQuery(ECC_WorldDynamic);
		auto const radius = _settings->_footRadius * _character->GetMesh()->GetComponentScale().GetAbsMax();
		// 빠른 재생이나 긴 프레임에서도 판정 구간과 겹친 발 궤적만 사용한다.
		auto const span = FMath::Max(_kickProgress - _previousKickProgress, UE_SMALL_NUMBER);
		auto const begin = FMath::Clamp((stage._hitStart - _previousKickProgress) / span, 0.0F, 1.0F);
		auto const end = FMath::Clamp((stage._hitEnd - _previousKickProgress) / span, 0.0F, 1.0F);
		GetWorld()->SweepMultiByObjectType(hits, FMath::Lerp(_previousFoot, foot, begin), FMath::Lerp(_previousFoot, foot, end), FQuat::Identity, objects, FCollisionShape::MakeSphere(radius), query);
		for (auto const& hit : hits)
		{
			TObjectPtr<AActor> const target = hit.GetActor();
			if (!IsValid(target) || target == GetOwner() || _hitTargets.Contains(target))
			{
				continue;
			}
			TObjectPtr<UCombatHealthComponent> const health = target->FindComponentByClass<UCombatHealthComponent>();
			if (!IsValid(health))
			{
				continue;
			}
			FCombatHitRequest request;
			request._baseDamage = stage._damage;
			request._attackerPosition = _character->GetActorLocation();
			request._point = hit.ImpactPoint;
			request._direction = (target->GetActorLocation() - request._attackerPosition).GetSafeNormal();
			request._attackSerial = _serial;
			request._source = ECombatHitSource::Kick;
			if (health->ReceiveCombatHit(request))
			{
				_hitTargets.Add(target);
			}
		}
	}
	_previousFoot = foot;
	_footInitialized = true;
}

float UCharacterGuardComponent::ReduceDamage(FCombatHitRequest const& request, float const damage)
{
	if (!_guarding || !IsValid(_settings) || _elapsed < _settings->_activationTime || !request._guardable || request._source == ECombatHitSource::GroundImpact)
	{
		return damage;
	}
	auto const direction = (request._attackerPosition - GetOwner()->GetActorLocation()).GetSafeNormal2D();
	auto const forward = FRotator(0, _facingYaw, 0).Vector();
	if (direction.ContainsNaN() || direction.IsNearlyZero() || FVector::DotProduct(forward, direction) + UE_KINDA_SMALL_NUMBER < FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(_settings->_halfAngle, 0.0F, 180.0F))))
	{
		return damage;
	}
	auto const reduced = damage * (1.0F - FMath::Clamp(_settings->_damageReduction, 0.0F, 1.0F));
	_onBlocked.Broadcast(damage - reduced, request._point);
	return reduced;
}
