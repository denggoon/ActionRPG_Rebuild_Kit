#include "CombatHitDetectionComponent.h"
#include "CombatHealthComponent.h"
#include "CharacterCombatComponent.h"
#include "CharacterAttackSet.h"
#include "WeaponPresentationComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"

UCombatHitDetectionComponent::UCombatHitDetectionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCombatHitDetectionComponent::BeginPlay()
{
	Super::BeginPlay();
	_combat = GetOwner()->FindComponentByClass<UCharacterCombatComponent>();
}

void UCombatHitDetectionComponent::QueueGroundImpact(FVector const& point)
{
	_groundPoint = point;
	_groundPending = true;
}

bool UCombatHitDetectionComponent::IsUnobstructed(FVector const& origin, FVector const& point, AActor const& target) const
{
	FCollisionQueryParams query;
	query.AddIgnoredActor(GetOwner());
	query.AddIgnoredActor(&target);
	FHitResult obstruction;
	return !GetWorld()->LineTraceSingleByObjectType(obstruction, origin, point,
		FCollisionObjectQueryParams(ECC_WorldStatic), query);
}

void UCombatHitDetectionComponent::HitTarget(UCombatHealthComponent& health, FVector const& point, float const damage, ECombatHitSource const source)
{
	TWeakObjectPtr<UCombatHealthComponent> const target = &health;
	if (_hitTargets.Contains(target))
	{
		return;
	}
	auto const direction = (health.GetOwner()->GetActorLocation() - GetOwner()->GetActorLocation()).GetSafeNormal2D();
	FCombatHitRequest request;
	request._baseDamage = damage;
	request._attackerPosition = GetOwner()->GetActorLocation();
	request._point = point;
	request._direction = direction;
	request._attackSerial = _serial;
	request._source = source;
	auto const stage = _combat->GetAttackStage();
	auto const cycle = _combat->GetComboCycle();
	if (health.ReceiveCombatHit(request, _combat->_attackSet->_damageRules))
	{
		_hitTargets.Add(target);
		++_confirmedHits;
		_lastHitStage = _combat->GetAttackStage();
		auto const hit = health.GetLastHit();
		_onConfirmedHit.Broadcast({health.GetOwner(), hit, stage, cycle});
		UE_LOG(LogTemp, Display, TEXT("훈련 타격: 단계=%d 대상=%s 구분=%d 배율=%.2f 피해=%.0f"), _lastHitStage, *health.GetOwner()->GetName(), static_cast<int32>(hit._position), hit._multiplier, hit._appliedDamage);
	}
}

void UCombatHitDetectionComponent::SweepBlade(FVector const& base, FVector const& tip, float const damage)
{
	FCollisionQueryParams query;
	query.AddIgnoredActor(GetOwner());
	TObjectPtr<USkeletalMeshComponent> const mesh = GetOwner()->FindComponentByClass<USkeletalMeshComponent>();
	auto const radius = _combat->_attackSet->_bladeTraceRadius * (IsValid(mesh) ? mesh->GetComponentScale().GetAbsMax() : 1.0F);
	auto const scan = [&](FVector const& start, FVector const& end)
	{
		TArray<FHitResult> results;
		GetWorld()->SweepMultiByObjectType(results, start, end, FQuat::Identity,
			FCollisionObjectQueryParams(ECC_WorldDynamic), FCollisionShape::MakeSphere(radius), query);
		for (auto const& result : results)
		{
			TObjectPtr<AActor> const actor = result.GetActor();
			TObjectPtr<UCombatHealthComponent> const health = IsValid(actor) ? actor->FindComponentByClass<UCombatHealthComponent>() : nullptr;
			if (IsValid(health) && IsUnobstructed(base, result.ImpactPoint, *actor) &&
				IsUnobstructed(GetOwner()->GetActorLocation() + FVector(0, 0, 30), result.ImpactPoint, *actor))
			{
				HitTarget(*health, result.ImpactPoint, damage);
			}
		}
	};
	// 현재 검날과 이전 프레임에서 이동한 경로를 함께 검사한다.
	scan(base, tip);
	if (_hasPreviousSample)
	{
		auto const travel = FMath::Max(FVector::Distance(base, _previousBase), FVector::Distance(tip, _previousTip));
		if (travel < 500.0F)
		{
			auto const samples = FMath::Clamp(FMath::CeilToInt(FVector::Distance(base, tip) / FMath::Max(radius, 1.0F)), 2, 16);
			for (int32 index = 0; index <= samples; ++index)
			{
				auto const fraction = static_cast<float>(index) / samples;
				scan(FMath::Lerp(_previousBase, _previousTip, fraction), FMath::Lerp(base, tip, fraction));
			}
		}
	}
}

void UCombatHitDetectionComponent::ApplyGroundImpact()
{
	_groundPending = false;
	FCollisionQueryParams query;
	query.AddIgnoredActor(GetOwner());
	TArray<FOverlapResult> overlaps;
	// 수평 거리와 높이 차를 함께 검사해 다른 층의 표적을 제외한다.
	auto const radius = _combat->_attackSet->_slamTraceRadius;
	GetWorld()->OverlapMultiByObjectType(overlaps, _groundPoint + FVector(0, 0, 70), FQuat::Identity,
		FCollisionObjectQueryParams(ECC_WorldDynamic), FCollisionShape::MakeSphere(radius), query);
	for (auto const& overlap : overlaps)
	{
		TObjectPtr<AActor> const actor = overlap.GetActor();
		TObjectPtr<UCombatHealthComponent> const health = IsValid(actor) ? actor->FindComponentByClass<UCombatHealthComponent>() : nullptr;
		if (IsValid(health) && FVector::DistSquared2D(actor->GetActorLocation(), _groundPoint) <= FMath::Square(radius) &&
			FMath::Abs(actor->GetActorLocation().Z - _groundPoint.Z) < 80.0F && IsUnobstructed(_groundPoint + FVector(0, 0, 60), actor->GetActorLocation() + FVector(0, 0, 100), *actor))
		{
			HitTarget(*health, _groundPoint, _combat->_attackSet->_airTrainingDamage, ECombatHitSource::GroundImpact);
		}
	}
}

void UCombatHitDetectionComponent::UpdateHitDetection()
{
	if (!IsValid(_combat) || !IsValid(_combat->_attackSet))
	{
		return;
	}
	if (_serial != _combat->GetAttackSerial())
	{
		_serial = _combat->GetAttackSerial();
		_hitTargets.Reset();
		_hasPreviousSample = false;
		_previousProgress = 0.0F;
	}
	if (_groundPending)
	{
		ApplyGroundImpact();
	}
	auto const presentation = _combat->GetPresentation();
	FVector base;
	FVector tip;
	if (!_combat->IsAttacking() || !IsValid(presentation) || !presentation->GetBladeSegment(base, tip))
	{
		_hasPreviousSample = false;
		return;
	}
	auto const progress = _combat->GetAttackProgress();
	auto const stage = _combat->GetAttackStage() - 1;
	auto active = false;
	auto damage = _combat->_attackSet->_airTrainingDamage;
	if (_combat->_attackSet->_stages.IsValidIndex(stage))
	{
		auto const& settings = _combat->_attackSet->_stages[stage];
		active = progress >= settings._trailStart && _previousProgress <= settings._trailEnd;
		damage = _combat->_attackSet->_trainingDamage.IsValidIndex(stage) ? _combat->_attackSet->_trainingDamage[stage] : 100.0F;
	}
	else
	{
		auto const phase = _combat->GetAirAttackPhase();
		active = !_combat->HasAirLanded() && ((phase == EAirAttackPhase::Striking && progress >= 0.35F) || phase == EAirAttackPhase::Descending);
	}
	if (active)
	{
		SweepBlade(base, tip, damage);
	}
	_previousBase = base;
	_previousTip = tip;
	_previousProgress = progress;
	_hasPreviousSample = true;
}
