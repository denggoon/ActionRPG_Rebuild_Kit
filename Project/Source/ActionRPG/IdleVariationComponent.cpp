#include "IdleVariationComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "CharacterTargetingComponent.h"
#include "CombatHealthComponent.h"
#include "CharacterCombatComponent.h"
#include "CharacterGuardComponent.h"
#include "CharacterDodgeComponent.h"

void UIdleVariationComponent::BeginPlay()
{
	Super::BeginPlay();
	_character = Cast<ACharacter>(GetOwner());
}

bool UIdleVariationComponent::IsPlaying() const
{
	TObjectPtr<UAnimInstance> const animation = _character.IsValid() ? _character->GetMesh()->GetAnimInstance() : nullptr;
	return IsValid(animation) && IsValid(_playing) && animation->Montage_IsPlaying(_playing);
}

void UIdleVariationComponent::NotifyActivity()
{
	_elapsed = 0;
	TObjectPtr<UAnimInstance> const animation = _character.IsValid() ? _character->GetMesh()->GetAnimInstance() : nullptr;
	if (IsValid(animation))
	{
		// 재생이 끝난 채 마지막 자세를 유지하는 인스턴스도 취소 대상이다.
		for (auto const montage : _montages)
		{
			if (IsValid(montage) && animation->Montage_IsActive(montage))
			{
				animation->Montage_Stop(0.18F, montage);
			}
		}
	}
	_playing = nullptr;
}

bool UIdleVariationComponent::CanStart() const
{
	if (!_character.IsValid())
	{
		return false;
	}
	TObjectPtr<UAnimInstance> const animation = _character->GetMesh()->GetAnimInstance();
	TObjectPtr<UCharacterTargetingComponent> const targeting = _character->FindComponentByClass<UCharacterTargetingComponent>();
	TObjectPtr<UCombatHealthComponent> const health = _character->FindComponentByClass<UCombatHealthComponent>();
	TObjectPtr<UCharacterCombatComponent> const combat = _character->FindComponentByClass<UCharacterCombatComponent>();
	TObjectPtr<UCharacterGuardComponent> const guard = _character->FindComponentByClass<UCharacterGuardComponent>();
	TObjectPtr<UCharacterDodgeComponent> const dodge = _character->FindComponentByClass<UCharacterDodgeComponent>();
	return IsValid(animation) && _character->GetCharacterMovement()->IsMovingOnGround()
		&& _character->GetVelocity().SizeSquared2D() <= 1
		&& _character->GetPendingMovementInputVector().IsNearlyZero()
		&& (!IsValid(targeting) || !targeting->IsLocked()) && (!IsValid(health) || !health->IsDefeated())
		&& (!IsValid(combat) || !combat->IsAttacking()) && (!IsValid(dodge) || !dodge->IsDodging())
		&& (!IsValid(guard) || !guard->LocksFacing())
		&& !animation->IsAnyMontagePlaying() && (!IsValid(_playing) || !animation->Montage_IsActive(_playing));
}

bool UIdleVariationComponent::Play(int32 const index)
{
	if (!_montages.IsValidIndex(index) || !IsValid(_montages[index]) || !CanStart())
	{
		return false;
	}
	TObjectPtr<UAnimInstance> const animation = _character->GetMesh()->GetAnimInstance();
	if (animation->Montage_Play(_montages[index]) <= 0.0F)
	{
		return false;
	}
	_elapsed = 0;
	_lastIndex = index;
	_playing = _montages[index];
	return true;
}

void UIdleVariationComponent::Update(float const deltaSeconds)
{
	if (!_character.IsValid())
	{
		return;
	}
	TObjectPtr<UCharacterTargetingComponent> const targeting = _character->FindComponentByClass<UCharacterTargetingComponent>();
	TObjectPtr<UCombatHealthComponent> const health = _character->FindComponentByClass<UCombatHealthComponent>();
	if (_character->GetVelocity().SizeSquared2D() > 1 || !_character->GetCharacterMovement()->IsMovingOnGround()
		|| (IsValid(targeting) && targeting->IsLocked()) || (IsValid(health) && health->IsDefeated()))
	{
		NotifyActivity();
		return;
	}
	if (!CanStart())
	{
		_elapsed = 0;
		return;
	}
	_playing = nullptr;
	_elapsed += deltaSeconds;
	if (_elapsed < FMath::Max(1.0F, _delay))
	{
		return;
	}
	TArray<int32> candidates;
	for (int32 index = 0; index < _montages.Num(); ++index)
	{
		if (IsValid(_montages[index]) && (index != _lastIndex || _montages.Num() == 1))
		{
			candidates.Add(index);
		}
	}
	_elapsed = 0;
	if (candidates.IsEmpty())
	{
		return;
	}
	Play(candidates[FMath::RandHelper(candidates.Num())]);
}
