#include "CharacterTargetingComponent.h"
#include "CharacterTargetingSettings.h"
#include "TargetableComponent.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

void UCharacterTargetingComponent::BeginPlay()
{
	Super::BeginPlay();
	_holdMode = IsValid(_settings) && _settings->_holdMode;
}

bool UCharacterTargetingComponent::IsLocked() const
{
	return _target.IsValid() && _target->IsAvailable();
}

FVector UCharacterTargetingComponent::GetFocusLocation() const
{
	return IsLocked() ? _target->GetFocusLocation() : GetOwner()->GetActorLocation();
}

FVector UCharacterTargetingComponent::GetForward() const
{
	auto const direction = (GetFocusLocation() - GetOwner()->GetActorLocation()).GetSafeNormal2D();
	return direction.IsNearlyZero() ? GetOwner()->GetActorForwardVector().GetSafeNormal2D() : direction;
}

bool UCharacterTargetingComponent::CanSee(UTargetableComponent const& target) const
{
	FCollisionQueryParams query;
	// 배경의 큰 단순 충돌체가 빈 공간까지 가리지 않도록 실제 표면을 검사한다.
	query.bTraceComplex = true;
	query.AddIgnoredActor(GetOwner());
	query.AddIgnoredActor(target.GetOwner());
	FHitResult hit;
	return !GetWorld()->LineTraceSingleByChannel(hit, GetOwner()->GetActorLocation() + FVector(0, 0, 40), target.GetFocusLocation(), ECC_Visibility, query);
}

TArray<TWeakObjectPtr<UTargetableComponent>> UCharacterTargetingComponent::Candidates() const
{
	TArray<TWeakObjectPtr<UTargetableComponent>> targets;
	TObjectPtr<APawn> const pawn = Cast<APawn>(GetOwner());
	TObjectPtr<APlayerController> const controller = IsValid(pawn) ? Cast<APlayerController>(pawn->GetController()) : nullptr;
	if (!IsValid(controller))
	{
		return targets;
	}
	int32 width = 0;
	int32 height = 0;
	controller->GetViewportSize(width, height);
	FCollisionObjectQueryParams objects;
	objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	objects.AddObjectTypesToQuery(ECC_Pawn);
	FCollisionQueryParams query;
	query.AddIgnoredActor(GetOwner());
	TArray<FOverlapResult> overlaps;
	auto const radius = IsValid(_settings) ? _settings->_acquireDistance : 1200.0F;
	GetWorld()->OverlapMultiByObjectType(overlaps, GetOwner()->GetActorLocation(), FQuat::Identity, objects, FCollisionShape::MakeSphere(radius), query);
	for (auto const& overlap : overlaps)
	{
		TObjectPtr<AActor> const actor = overlap.GetActor();
		TObjectPtr<UTargetableComponent> const target = IsValid(actor) ? actor->FindComponentByClass<UTargetableComponent>() : nullptr;
		FVector2D screen;
		if (IsValid(target) && target->IsAvailable() && FVector::DistSquared(GetOwner()->GetActorLocation(), actor->GetActorLocation()) <= FMath::Square(radius)
			&& controller->ProjectWorldLocationToScreen(target->GetFocusLocation(), screen, true)
			&& screen.X >= 0 && screen.X <= width && screen.Y >= 0 && screen.Y <= height && CanSee(*target))
		{
			targets.AddUnique(target);
		}
	}
	return targets;
}

bool UCharacterTargetingComponent::Select(UTargetableComponent& target)
{
	if (!target.IsAvailable())
	{
		return false;
	}
	_target = &target;
	_invalidTime = 0;
	return true;
}

void UCharacterTargetingComponent::Release()
{
	_target.Reset();
	_invalidTime = 0;
}

void UCharacterTargetingComponent::Toggle()
{
	if (IsLocked())
	{
		Release();
		return;
	}
	TObjectPtr<APawn> const pawn = Cast<APawn>(GetOwner());
	TObjectPtr<APlayerController> const controller = IsValid(pawn) ? Cast<APlayerController>(pawn->GetController()) : nullptr;
	if (!IsValid(controller))
	{
		return;
	}
	int32 width = 0;
	int32 height = 0;
	controller->GetViewportSize(width, height);
	auto best = TNumericLimits<float>::Max();
	for (auto const& target : Candidates())
	{
		FVector2D screen;
		controller->ProjectWorldLocationToScreen(target->GetFocusLocation(), screen, true);
		auto const score = FVector2D::Distance(screen, FVector2D(width * 0.5, height * 0.5)) / FMath::Max(width, 1)
			+ FVector::Distance(GetOwner()->GetActorLocation(), target->GetOwner()->GetActorLocation()) / 1200 * 0.15;
		if (score < best)
		{
			best = score;
			Select(*target);
		}
	}
}

void UCharacterTargetingComponent::SwitchTarget(bool const previous)
{
	if (!IsLocked())
	{
		Toggle();
		return;
	}
	TObjectPtr<APawn> const pawn = Cast<APawn>(GetOwner());
	TObjectPtr<APlayerController> const controller = Cast<APlayerController>(pawn->GetController());
	auto candidates = Candidates();
	candidates.AddUnique(_target);
	candidates.Sort([&](auto const& left, auto const& right)
	{
		FVector2D a;
		FVector2D b;
		controller->ProjectWorldLocationToScreen(left->GetFocusLocation(), a, true);
		controller->ProjectWorldLocationToScreen(right->GetFocusLocation(), b, true);
		return a.X == b.X ? left->GetOwner()->GetUniqueID() < right->GetOwner()->GetUniqueID() : a.X < b.X;
	});
	auto const current = candidates.IndexOfByKey(_target);
	if (candidates.Num() > 1 && current != INDEX_NONE)
	{
		Select(*candidates[(current + candidates.Num() + (previous ? -1 : 1)) % candidates.Num()]);
	}
}

void UCharacterTargetingComponent::Update(float const deltaSeconds)
{
	if (!_target.IsValid() || !_target->IsAvailable())
	{
		Release();
		return;
	}
	auto const distance = IsValid(_settings) ? _settings->_releaseDistance : 1500.0F;
	auto const grace = IsValid(_settings) ? _settings->_occlusionGrace : 0.5F;
	auto const valid = FVector::DistSquared(GetOwner()->GetActorLocation(), _target->GetOwner()->GetActorLocation()) < FMath::Square(distance) && CanSee(*_target);
	_invalidTime = valid ? 0 : _invalidTime + deltaSeconds;
	if (_invalidTime > grace)
	{
		Release();
	}
}
