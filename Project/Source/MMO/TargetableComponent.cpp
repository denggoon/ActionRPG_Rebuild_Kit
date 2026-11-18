#include "TargetableComponent.h"
#include "CombatHealthComponent.h"
#include "GameFramework/Actor.h"

bool UTargetableComponent::IsAvailable() const
{
	TObjectPtr<UCombatHealthComponent> const health = GetOwner()->FindComponentByClass<UCombatHealthComponent>();
	return _enabled && !GetOwner()->IsActorBeingDestroyed() && (!IsValid(health) || !health->IsDefeated());
}

FVector UTargetableComponent::GetFocusLocation() const
{
	return GetOwner()->GetActorLocation() + _focusOffset;
}
