#include "CombatHealthComponent.h"
#include "CharacterDodgeComponent.h"
#include "CharacterGuardComponent.h"
#include "CombatDamageLibrary.h"
#include "Engine/World.h"
#include "TimerManager.h"

UCombatHealthComponent::UCombatHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCombatHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	_maximumHealth = FMath::Max(_maximumHealth, 1.0F);
	_currentHealth = _maximumHealth;
}

void UCombatHealthComponent::EndPlay(EEndPlayReason::Type const reason)
{
	GetWorld()->GetTimerManager().ClearTimer(_restoreTimer);
	Super::EndPlay(reason);
}

bool UCombatHealthComponent::ReceiveHit(float const damage, FVector const point, FVector const direction)
{
	FCombatHitRequest request;
	request._baseDamage = damage;
	request._point = point;
	request._direction = direction;
	request._attackerPosition = GetOwner()->GetActorLocation() - direction.GetSafeNormal() * 100.0F;
	return ReceiveCombatHit(request);
}

bool UCombatHealthComponent::ReceiveCombatHit(FCombatHitRequest const& request, TObjectPtr<UCombatDamageRules> const rules)
{
	if (IsDefeated() || IsInvulnerable() || !FMath::IsFinite(request._baseDamage) || request._baseDamage <= 0.0F)
	{
		return false;
	}
	auto hit = FCombatDamageLibrary::Calculate(request, GetOwner()->GetActorTransform(), rules, _allowDirectionalBonus);
	if (!FMath::IsFinite(hit._calculatedDamage) || hit._calculatedDamage <= 0)
	{
		return false;
	}
	TObjectPtr<UCharacterGuardComponent> const guard = GetOwner()->FindComponentByClass<UCharacterGuardComponent>();
	auto const damage = IsValid(guard) ? guard->ReduceDamage(request, hit._calculatedDamage) : hit._calculatedDamage;
	hit._preventedDamage = hit._calculatedDamage - damage;
	hit._guarded = hit._preventedDamage > 0;
	auto const applied = FMath::Min(damage, _currentHealth);
	hit._appliedDamage = applied;
	_lastHit = hit;
	_currentHealth -= applied;
	if (IsValid(guard) && (IsDefeated() || (applied > 0 && !hit._guarded)))
	{
		guard->CancelGuard();
	}
	_totalDamage += applied;
	++_hitCount;
	if (applied > 0)
	{
		_onHit.Broadcast(applied, hit._point, hit._direction);
	}
	_onHitResolved.Broadcast(hit);
	if (IsDefeated())
	{
		_onDefeated.Broadcast();
		if (_autoRestore)
		{
			GetWorld()->GetTimerManager().SetTimer(_restoreTimer, this, &UCombatHealthComponent::Restore, FMath::Max(_restoreDelay, 0.1F));
		}
	}
	return true;
}

bool UCombatHealthComponent::IsInvulnerable() const
{
	TObjectPtr<UCharacterDodgeComponent> const dodge = GetOwner()->FindComponentByClass<UCharacterDodgeComponent>();
	return IsValid(dodge) && dodge->IsInvulnerable();
}

void UCombatHealthComponent::Restore()
{
	GetWorld()->GetTimerManager().ClearTimer(_restoreTimer);
	_currentHealth = _maximumHealth;
	_totalDamage = 0.0F;
	_hitCount = 0;
	_lastHit = {};
	_onRestored.Broadcast();
}

float UCombatHealthComponent::GetRestoreRemaining() const
{
	return FMath::Max(0.0F, GetWorld()->GetTimerManager().GetTimerRemaining(_restoreTimer));
}
