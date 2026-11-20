#include "CameraOcclusionComponent.h"
#include "CameraOcclusionZone.h"
#include "Camera/CameraTypes.h"
#include "Components/MeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodySetup.h"
#include "Engine/OverlapResult.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Stats/Stats.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

DECLARE_CYCLE_STAT(TEXT("카메라 구조물 표시"), STAT_CameraVisibility, STATGROUP_Game);

namespace
{
	constexpr int32 fadeIndex = 24;
	constexpr int32 silhouetteStencil = 240;
	bool IsEligible(TObjectPtr<UMeshComponent> const mesh, TObjectPtr<AActor> const owner)
	{
		return IsValid(mesh) && IsValid(mesh->GetOwner()) && mesh->GetOwner() != owner
			&& !mesh->GetOwner()->IsHidden()
			&& !mesh->GetOwner()->IsA<APawn>() && mesh->IsA<UStaticMeshComponent>()
			&& !mesh->IsA<UInstancedStaticMeshComponent>() && mesh->IsVisible()
			&& !mesh->ComponentHasTag(TEXT("CameraOcclusionIgnore"))
			&& !mesh->GetOwner()->ActorHasTag(TEXT("CameraOcclusionIgnore"))
			&& (mesh->Bounds.BoxExtent.Z > 25 || mesh->ComponentHasTag(TEXT("CameraOcclusionThinSurface")));
	}
}

UCameraOcclusionComponent::UCameraOcclusionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	ConstructorHelpers::FObjectFinder<UMaterialInterface> const material(TEXT("/Game/Camera/Occlusion/M_PCVisibility.M_PCVisibility"));
	_silhouetteMaterial = material.Object;
}

float UCameraOcclusionComponent::DecodeLegacyDisplay(float const fade, float const mode, float const silhouette)
{
    if (fade > .5F)
    {
        return mode > 1.5F ? 3.0F : mode > .5F ? 2.0F : 1.0F;
    }
    return silhouette > .5F ? 4.0F : 0.0F;
}

float UCameraOcclusionComponent::GetDisplay() const
{
    return DecodeLegacyDisplay(_fadeEnabled, _fadeMode, _silhouetteEnabled);
}

void UCameraOcclusionComponent::ApplyDisplay(float const value)
{
    auto const mode = static_cast<ECameraOcclusionDisplay>(FMath::Clamp(FMath::RoundToInt(value), 0, 4));
    auto const fade = mode == ECameraOcclusionDisplay::Fade
        || mode == ECameraOcclusionDisplay::Dither || mode == ECameraOcclusionDisplay::Cutout;
    auto const silhouette = mode == ECameraOcclusionDisplay::Silhouette;
    auto const materialMode = mode == ECameraOcclusionDisplay::Cutout ? 2.0F
        : mode == ECameraOcclusionDisplay::Dither ? 1.0F : 0.0F;
    if ((_fadeEnabled > .5F) != fade || (_silhouetteEnabled > .5F) != silhouette || _fadeMode != materialMode)
    {
        Restore();
        _fadeEnabled = fade ? 1.0F : 0.0F;
        _fadeMode = materialMode;
        _silhouetteEnabled = silhouette ? 1.0F : 0.0F;
    }
}

bool UCameraOcclusionComponent::SupportsFade(TObjectPtr<UMeshComponent> const mesh) const
{
	BeginQueryFrame();
	if (_supportFrameCache.Contains(mesh))
	{
		return _supportFrameCache[mesh];
	}
	if ((!IsEligible(mesh, GetOwner()) && (!IsValid(mesh) || !mesh->IsA<UInstancedStaticMeshComponent>()))
        || mesh->GetNumMaterials() == 0)
	{
		return false;
	}
    bool hasSurface = false;
	for (auto const material : mesh->GetMaterials())
	{
        if (IsValid(material) && IsValid(material->GetMaterial())
            && material->GetMaterial()->MaterialDomain == MD_DeferredDecal)
        {
            continue;
        }
		float supported = 0;
		if (!IsValid(material) || !material->GetScalarParameterValue(FMaterialParameterInfo(TEXT("CameraOcclusionSupported")), supported) || supported < 0.5F)
		{
			_supportFrameCache.Add(mesh, false);
			return false;
		}
        hasSurface = true;
	}
	_supportFrameCache.Add(mesh, hasSurface);
	return hasSurface;
}

FVector UCameraOcclusionComponent::GetVisibilityRayStart(FVector const& camera, FVector const& point) const
{
    return _orthographicForward.IsNearlyZero() ? camera
        : point - _orthographicForward * FVector::DotProduct(point - camera, _orthographicForward);
}

TArray<TWeakObjectPtr<UMeshComponent>> UCameraOcclusionComponent::FindBlockers(FVector const& camera, FVector const& focus) const
{
	TArray<TWeakObjectPtr<UMeshComponent>> result;
	FCollisionObjectQueryParams objects;
	objects.AddObjectTypesToQuery(ECC_WorldStatic);
	objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	auto origins = _visibilityPoints;
	origins.Add(focus);
	for (auto const& origin : origins)
	{
		for (bool const complex : {false, true})
		{
			FCollisionQueryParams query(SCENE_QUERY_STAT(CameraOcclusion), complex, GetOwner());
			TArray<FHitResult> hits;
			GetWorld()->SweepMultiByObjectType(hits, origin, GetVisibilityRayStart(camera, origin), FQuat::Identity, objects,
				FCollisionShape::MakeSphere(_probeRadius), query);
			for (auto const& hit : hits)
			{
				TObjectPtr<UMeshComponent> const mesh = Cast<UMeshComponent>(hit.GetComponent());
				if (IsEligible(mesh, GetOwner()))
				{
					result.AddUnique(mesh);
				}
			}
		}
	}
	return result;
}

void UCameraOcclusionComponent::UpdateVisibility(FVector const& camera, FVector const& focus, float const deltaSeconds,
    FVector const& orthographicForward)
{
	SCOPE_CYCLE_COUNTER(STAT_CameraVisibility);
    _orthographicForward = orthographicForward;
	BeginQueryFrame();
	_supportFrameCache.Reset();
	_clock += FMath::Max(0.0F, deltaSeconds);
	_unsupported = 0;
	_activeZones = 0;
	UpdateVisibilityPoints();
	auto const blockers = CanFadeNow() || _silhouetteEnabled > .5F ? FindBlockers(camera, focus) : TArray<TWeakObjectPtr<UMeshComponent>>();
	_silhouetteQueryElapsed += FMath::Max(0.0F, deltaSeconds);
	if (_silhouetteEnabled <= .5F || _silhouetteStrength <= 0 )
	{
		_silhouetteLastBlocked = false;
		_silhouetteConfirmations = 0;
		_silhouetteOccluder.Reset();
		_silhouetteQueryElapsed = .1F;
	}
	else if (deltaSeconds <= 0 || _silhouetteQueryElapsed >= .1F)
	{
		// 페이드 후보를 재사용하고 추가 정밀 검사는 초당 10회로 제한한다.
        RefreshTreeShapes();
        auto occluder = FindSilhouetteOccluder(camera, focus, blockers);
        if (!occluder.IsValid())
        {
            occluder = FindTreeOccluder(camera);
        }
		_silhouetteConfirmations = occluder.IsValid() ? (occluder == _silhouetteOccluder ? FMath::Min(2, _silhouetteConfirmations + 1) : 1) : 0;
		_silhouetteOccluder = occluder;
		_silhouetteLastBlocked = occluder.IsValid();
		_silhouetteQueryElapsed = 0;
		++_silhouetteQueryCount;
	}
	auto const silhouetteBlocked = _silhouetteLastBlocked && (_silhouetteConfirmations >= 2 || deltaSeconds <= 0);
	if (silhouetteBlocked)
	{
		_silhouetteClearTime = 0;
		_silhouetteTarget = true;
	}
	else
	{
		_silhouetteClearTime += FMath::Max(0.0F, deltaSeconds);
		if (deltaSeconds <= 0 || _silhouetteClearTime >= .12F || _silhouetteEnabled <= .5F || _silhouetteStrength <= 0)
		{
			_silhouetteTarget = false;
		}
	}
	auto const silhouetteTarget = _silhouetteTarget ? 1.0F : 0.0F;
	_silhouetteAmount = deltaSeconds <= 0 || _silhouetteEnabled <= .5F || _silhouetteStrength <= 0 ? silhouetteTarget :
		FMath::FInterpConstantTo(_silhouetteAmount, silhouetteTarget, deltaSeconds, 1.0F / .15F);
	TMap<TWeakObjectPtr<UMeshComponent>, bool> selected;
    TMap<TWeakObjectPtr<UMeshComponent>, TSet<int32>> treeTargets;
	if (CanFadeNow())
	{
		for (auto const mesh : blockers)
		{
			if (SupportsFade(mesh.Get()))
			{
				selected.Add(mesh, false);
			}
			else
			{
				++_unsupported;
			}
		}
        RefreshTreeShapes();
        treeTargets = FindTreeFadeTargets(camera);
        for (auto const& entry : treeTargets)
        {
            TObjectPtr<UInstancedStaticMeshComponent> const instances = Cast<UInstancedStaticMeshComponent>(entry.Key.Get());
            auto const owned = _bindings.ContainsByPredicate([&entry](auto const& binding)
            {
                return binding._mesh == entry.Key;
            });
            if (SupportsFade(entry.Key.Get()) && (!IsValid(instances) || instances->NumCustomDataFloats == 0 || owned))
            {
                selected.Add(entry.Key, false);
            }
            else
            {
                ++_unsupported;
            }
        }
	}
	RefreshZones();
	if (_zoneEnabled > 0.5F)
	{
		for (auto const zoneRef : _zones)
		{
			TObjectPtr<ACameraOcclusionZone> const zone = zoneRef.Get();
			if (!IsValid(zone) || !zone->Contains(GetOwner()->GetActorLocation()))
			{
				continue;
			}
			++_activeZones;
			for (auto const meshRef : zone->GetMembers())
			{
			if (IsEligible(meshRef.Get(), GetOwner()) && SupportsFade(meshRef.Get()))
				{
					selected.Add(meshRef, true);
				}
			}
		}
	}
	for (auto const& entry : selected)
	{
		auto const index = _bindings.IndexOfByPredicate([&entry](auto const& binding) { return binding._mesh == entry.Key; });
		if (index == INDEX_NONE)
		{
			FCameraOcclusionBinding binding;
			binding._mesh = entry.Key;
			binding._originalData = entry.Key->GetCustomPrimitiveData().Data;
			binding._lastSeen = _clock;
			binding._zone = entry.Value;
            if (TObjectPtr<UInstancedStaticMeshComponent> const instances = Cast<UInstancedStaticMeshComponent>(entry.Key.Get()); IsValid(instances))
            {
                instances->SetNumCustomDataFloats(1);
            }
			_bindings.Add(MoveTemp(binding));
		}
		else
		{
			_bindings[index]._lastSeen = _clock;
			_bindings[index]._zone = entry.Value;
		}
	}
	for (int32 index = _bindings.Num() - 1; index >= 0; --index)
	{
		auto& binding = _bindings[index];
		auto const mesh = binding._mesh.Get();
		if (!IsValid(mesh))
		{
			_bindings.RemoveAtSwap(index);
			continue;
		}
		auto const enabled = binding._zone ? _zoneEnabled > 0.5F : CanFadeNow();
		auto const target = enabled && (selected.Contains(binding._mesh) || _clock - binding._lastSeen < _clearDelay) ? 1.0F : 0.0F;
		binding._amount = deltaSeconds <= 0 || !enabled ? target : FMath::FInterpConstantTo(binding._amount, target, deltaSeconds, 1.0F / FMath::Max(0.01F, _fadeDuration));
        TObjectPtr<UInstancedStaticMeshComponent> const instances = Cast<UInstancedStaticMeshComponent>(mesh);
        if (IsValid(instances))
        {
            auto const indices = treeTargets.Find(binding._mesh);
            if (enabled && indices)
            {
                for (auto const instanceIndex : *indices)
                {
                    binding._instances.FindOrAdd(instanceIndex);
                }
            }
            for (auto it = binding._instances.CreateIterator(); it; ++it)
            {
                auto const instanceTarget = enabled && indices && indices->Contains(it.Key()) ? 1.0F : 0.0F;
                auto const amount = deltaSeconds <= 0 || !enabled ? instanceTarget
                    : FMath::FInterpConstantTo(it.Value(), instanceTarget, deltaSeconds, 1.0F / FMath::Max(.01F, _fadeDuration));
                if (amount != it.Value())
                {
                    instances->SetCustomDataValue(it.Key(), 0, amount, true);
                    it.Value() = amount;
                }
                if (amount <= 0 && instanceTarget <= 0)
                {
                    it.RemoveCurrent();
                }
            }
        }
        if (binding._amount <= 0 && target <= 0 && binding._instances.IsEmpty())
        {
            RestoreBinding(binding);
            _bindings.RemoveAtSwap(index);
            continue;
        }

		auto const write = [&mesh](int32 const slot, float const value)
		{
			auto const& current = mesh->GetCustomPrimitiveData().Data;
			if (!current.IsValidIndex(slot) || current[slot] != value)
			{
				mesh->SetCustomPrimitiveDataFloat(slot, value);
			}
		};
		write(fadeIndex, IsValid(instances) ? 1.0F : binding._amount);
		write(25, (binding._zone ? 0 : _fadeMode) + (IsValid(instances) ? 4.0F : 0.0F));
		write(26, _cutoutRadius);
		write(27, binding._zone ? 0 : _minimumOpacity);
		write(28, focus.X);
		write(29, focus.Y);
		write(30, focus.Z);
	}
	UpdateSilhouette();
}

TWeakObjectPtr<UMeshComponent> UCameraOcclusionComponent::FindSilhouetteOccluder(FVector const& camera, FVector const& focus, TArray<TWeakObjectPtr<UMeshComponent>> const& candidates) const
{
	if (candidates.IsEmpty())
	{
		return {};
	}
	// 후보의 단순 충돌 덩어리 대신 카메라에서 보이는 실제 표면을 확인한다.
	FCollisionObjectQueryParams objects;
	objects.AddObjectTypesToQuery(ECC_WorldStatic);
	objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	auto points = _visibilityPoints;
	points.Add(focus);
	TWeakObjectPtr<UMeshComponent> footOccluder;
	int32 feetHits = 0;
	for (auto const& point : points)
	{
		FCollisionQueryParams query(SCENE_QUERY_STAT(CameraSilhouetteOcclusion), true, GetOwner());
		TArray<FHitResult> hits;
        auto const rayStart = GetVisibilityRayStart(camera, point);
		GetWorld()->LineTraceMultiByObjectType(hits, rayStart, point, objects, query);
		auto const length = FVector::Distance(rayStart, point);
		for (auto const& hit : hits)
		{
			TObjectPtr<UStaticMeshComponent> const mesh = Cast<UStaticMeshComponent>(hit.GetComponent());
			if (hit.bStartPenetrating || hit.Distance <= 2 || hit.Distance >= length - 8 || !IsEligible(mesh, GetOwner()) || !candidates.Contains(mesh))
			{
				continue;
			}
			TObjectPtr<UBodySetup> const body = mesh->GetStaticMesh() ? mesh->GetStaticMesh()->GetBodySetup() : nullptr;
			if (!IsValid(body) || body->GetCollisionTraceFlag() == CTF_UseSimpleAsComplex)
			{
				continue;
			}
#if !UE_BUILD_SHIPPING
			if (FParse::Param(FCommandLine::Get(), TEXT("SilhouetteDiagnostics")))
			{
				UE_LOG(LogTemp, Display, TEXT("SILHOUETTE_HIT actor=%s mesh=%s complex=1 point=%s camera=%s distance=%.2f"),
					*mesh->GetOwner()->GetName(), *mesh->GetName(), *point.ToString(), *camera.ToString(), hit.Distance);
			}
#endif
			if (point.Z < GetOwner()->GetActorLocation().Z - 20)
			{
				feetHits = footOccluder == mesh ? feetHits + 1 : 1;
				footOccluder = mesh;
				if (feetHits >= 2)
				{
					return footOccluder;
				}
				break;
			}
			return mesh;
		}
	}
	return {};
}

void UCameraOcclusionComponent::UpdateSilhouette()
{
	if (_silhouetteEnabled <= 0.5F)
	{
		for (auto const& binding : _silhouettes)
		{
			if (binding._mesh.IsValid())
			{
				binding._mesh->SetRenderCustomDepth(binding._customDepth);
				binding._mesh->SetCustomDepthStencilValue(binding._stencil);
			}
		}
		_silhouettes.Reset();
		return;
	}
	TArray<TObjectPtr<UMeshComponent>> meshes;
	GetOwner()->GetComponents(meshes);
	for (auto const mesh : meshes)
	{
		if (!_silhouettes.ContainsByPredicate([&mesh](auto const& item) { return item._mesh == mesh; }))
		{
			FCameraSilhouetteBinding binding;
			binding._mesh = mesh;
			binding._customDepth = mesh->bRenderCustomDepth;
			binding._stencil = mesh->CustomDepthStencilValue;
			_silhouettes.Add(binding);
		}
		mesh->SetRenderCustomDepth(true);
		mesh->SetCustomDepthStencilValue(silhouetteStencil);
	}
}

void UCameraOcclusionComponent::ApplyPostProcess(FMinimalViewInfo& view)
{
	auto amount = _silhouetteAmount;
#if !UE_BUILD_SHIPPING
	// 가림 판정과 깊이 경계 문제를 분리하는 검증 실행에서만 강제 적용한다.
	static bool const force = FParse::Param(FCommandLine::Get(), TEXT("SilhouetteForcePostProcess"));
	if (force)
	{
		amount = 1;
	}
#endif
	if (_silhouetteEnabled <= 0.5F || _silhouetteStrength <= 0 || amount <= 0 || !IsValid(_silhouetteMaterial))
	{
		return;
	}
	if (!IsValid(_silhouetteDynamic))
	{
		_silhouetteDynamic = UMaterialInstanceDynamic::Create(_silhouetteMaterial, this);
	}
	_silhouetteDynamic->SetScalarParameterValue(TEXT("Strength"), _silhouetteStrength * amount);
	view.PostProcessSettings.AddBlendable(_silhouetteDynamic, 1);
	view.PostProcessBlendWeight = 1;
}

void UCameraOcclusionComponent::RestoreBinding(FCameraOcclusionBinding const& binding)
{
    if (!binding._mesh.IsValid())
    {
        return;
    }
    for (int32 slot = fadeIndex; slot < 31; ++slot)
    {
        binding._mesh->SetCustomPrimitiveDataFloat(slot, binding._originalData.IsValidIndex(slot) ? binding._originalData[slot] : 0);
    }
    if (TObjectPtr<UInstancedStaticMeshComponent> const instances = Cast<UInstancedStaticMeshComponent>(binding._mesh.Get()); IsValid(instances))
    {
        instances->SetNumCustomDataFloats(0);
    }
}

void UCameraOcclusionComponent::Restore()
{
    for (auto const& binding : _bindings)
    {
        RestoreBinding(binding);
    }
	_bindings.Reset();
	_treeRefreshAt = -1;
	_treeShapes.Reset();
	_silhouetteAmount = 0;
	_silhouetteConfirmations = 0;
	_silhouetteOccluder.Reset();
	_silhouetteClearTime = 0;
	_silhouetteTarget = false;
	_silhouetteQueryElapsed = .1F;
	_silhouetteLastBlocked = false;
	_silhouetteQueryCount = 0;
	auto const enabled = _silhouetteEnabled;
	_silhouetteEnabled = 0;
	UpdateSilhouette();
	_silhouetteEnabled = enabled;
	ResetCameraState();
}

void UCameraOcclusionComponent::EndPlay(EEndPlayReason::Type const reason)
{
	Restore();
	Super::EndPlay(reason);
}

FString UCameraOcclusionComponent::GetReadout() const
{
	return FString::Printf(TEXT("가림 처리 %d개 · 구역 %d개%s%s%s · PC 내부 진입 방지"), _bindings.Num(), _activeZones,
		_unsupported > 0 ? *FString::Printf(TEXT(" · 미지원 재질 %d개"), _unsupported) : TEXT(""),
		_recoveryKind.IsNone() ? TEXT("") : *FString::Printf(TEXT(" · %s"), *_recoveryKind.ToString()),
		_limitedView ? TEXT(" · 시야 확보 제한") : TEXT(""));
}
