#include "CameraOcclusionZone.h"
#include "Components/BoxComponent.h"
#include "Components/MeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

ACameraOcclusionZone::ACameraOcclusionZone()
{
	_bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("OcclusionBounds"));
	SetRootComponent(_bounds);
	_bounds->SetBoxExtent(FVector(300, 300, 200));
	_bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	_bounds->SetHiddenInGame(true);
	PrimaryActorTick.bCanEverTick = false;
}

bool ACameraOcclusionZone::Contains(FVector const& location) const
{
	return FBox(-_bounds->GetUnscaledBoxExtent(), _bounds->GetUnscaledBoxExtent()).IsInsideOrOn(
		_bounds->GetComponentTransform().InverseTransformPosition(location));
}

TArray<TWeakObjectPtr<UMeshComponent>> const& ACameraOcclusionZone::GetMembers() const
{
	auto const now = GetWorld()->GetTimeSeconds();
	if (_memberRefresh >= 0 && now - _memberRefresh < 1)
	{
		return _cachedMembers;
	}
	_memberRefresh = now;
	_cachedMembers.Reset();
	auto const append = [&](TObjectPtr<AActor> const actor)
	{
		if (!IsValid(actor))
		{
			return;
		}
		TArray<TObjectPtr<UMeshComponent>> meshes;
		actor->GetComponents(meshes);
		for (auto const mesh : meshes)
		{
			_cachedMembers.AddUnique(mesh);
		}
	};
	for (auto const& member : _members)
	{
		append(member.Get());
	}
	if (!_memberTag.IsNone())
	{
		for (TActorIterator<AActor> actor(GetWorld()); actor; ++actor)
		{
			if (actor->ActorHasTag(_memberTag))
			{
				append(*actor);
			}
		}
	}
	return _cachedMembers;
}

namespace
{
	TArray<TWeakObjectPtr<ACameraOcclusionZone>> activeZones;
}

void ACameraOcclusionZone::BeginPlay()
{
	Super::BeginPlay();
	activeZones.AddUnique(this);
}

void ACameraOcclusionZone::EndPlay(EEndPlayReason::Type const reason)
{
	activeZones.RemoveAll([this](auto const zone) { return !zone.IsValid() || zone.Get() == this; });
	Super::EndPlay(reason);
}

TArray<TWeakObjectPtr<ACameraOcclusionZone>> ACameraOcclusionZone::GetActiveZones(TObjectPtr<UWorld> const world)
{
	TArray<TWeakObjectPtr<ACameraOcclusionZone>> result;
	for (auto const zone : activeZones)
	{
		if (zone.IsValid() && zone->GetWorld() == world)
		{
			result.Add(zone);
		}
	}
	return result;
}
