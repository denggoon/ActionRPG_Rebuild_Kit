#include "CameraOcclusionComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Stats/Stats.h"

DECLARE_CYCLE_STAT(TEXT("카메라 시야 회복"), STAT_CameraRecovery, STATGROUP_Game);

namespace
{
	bool IsObstacle(TObjectPtr<UPrimitiveComponent> const component)
	{
		return IsValid(component) && IsValid(component->GetOwner())
			&& !component->GetOwner()->IsA<APawn>() && !component->GetOwner()->IsHidden()
			&& component->GetCollisionResponseToChannel(ECC_Camera) == ECR_Block;
	}
}

void UCameraOcclusionComponent::ResetCameraState()
{
	_traceResults.Reset();
	_supportFrameCache.Reset();
	_solverInitialized = false;
    _automaticDistance.Reset();
    _previousDesiredCamera=FVector::ZeroVector;
    _collisionEmergencyCount=0;
    _predictionQueryCount=0;
	_atMinimum = false;
	_limitedView = false;
	_distanceRecovery = false;
	_requestedDistance = 0;
	_minimumPcDistance = 0;
	_distanceReturnElapsed = -1;
	_offsetReturnElapsed = -1;
	_recoveryElapsed = 0;
	_recoveryHold = 0;
	_clearElapsed = 0;
	_searchElapsed = 0;
	_manualCooldown = 0;
	_recoveryOffset = FVector::ZeroVector;
	_transitionOffset = FVector::ZeroVector;
	_recoveryKind = NAME_None;
}

void UCameraOcclusionComponent::NotifyManualControl()
{
	_manualCooldown = 0.8F;
	_recoveryElapsed = 0;
	_recoveryHold = 0;
	_recoveryOffset = FVector::ZeroVector;
	_transitionOffset = FVector::ZeroVector;
	_recoveryKind = NAME_None;
}

bool UCameraOcclusionComponent::CanFadeNow() const
{
	return _fadeEnabled > 0.5F && (_fadeTrigger < 0.5F || !_collisionActive || _atMinimum);
}

FVector UCameraOcclusionComponent::ProtectCharacter(FVector const& camera, FVector const& focus) const
{
	TObjectPtr<ACharacter> const character = Cast<ACharacter>(GetOwner());
	if (!IsValid(character))
	{
		return camera;
	}
	auto center = character->GetActorLocation();
	auto radius = static_cast<double>(character->GetCapsuleComponent()->GetScaledCapsuleRadius());
	auto halfHeight = static_cast<double>(character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	if (IsValid(character->GetMesh()))
	{
		auto const bounds = character->GetMesh()->Bounds;
		if (bounds.BoxExtent.Z > 1)
		{
			center = bounds.Origin;
			halfHeight = FMath::Max(halfHeight, bounds.BoxExtent.Z);
			radius = FMath::Max(radius, FMath::Min(FMath::Max(bounds.BoxExtent.X, bounds.BoxExtent.Y), radius * 2));
		}
	}
	// 머리카락과 카메라 앞면이 몸 안으로 들어가지 않도록 여유를 둔다.
	radius += FMath::Max(15.0F, _safetyRadius);
	auto const axisHalf = FMath::Max(0.0, halfHeight - radius);
	auto const closest = FVector(center.X, center.Y, FMath::Clamp(camera.Z, center.Z - axisHalf, center.Z + axisHalf));
	auto const delta = camera - closest;
	if (delta.SizeSquared() >= FMath::Square(radius))
	{
		return camera;
	}
	auto direction = delta.GetSafeNormal();
	if (direction.IsNearlyZero())
	{
		direction = (camera - focus).GetSafeNormal();
	}
	if (direction.IsNearlyZero())
	{
		direction = -character->GetActorForwardVector();
	}
	return closest + direction * (radius + 1);
}

FVector UCameraOcclusionComponent::KeepMinimumDistance(FVector const& camera, FVector const& focus) const
{
	auto const center = GetOwner()->GetActorLocation() + FVector(0, 0, 35);
	if (FVector::Distance(camera, center) + .01 >= _minimumPcDistance)
	{
		return camera;
	}
	auto const direction = (camera - focus).GetSafeNormal(UE_SMALL_NUMBER, -GetOwner()->GetActorForwardVector());
	auto const origin = focus - center;
	auto const projection = FVector::DotProduct(origin, direction);
	auto const discriminant = projection * projection + _minimumPcDistance * _minimumPcDistance - origin.SizeSquared();
	auto const distance = -projection + FMath::Sqrt(FMath::Max(0.0, discriminant));
	return focus + direction * FMath::Max(0.0, distance);
}

bool UCameraOcclusionComponent::IsCameraPositionFree(FVector const& camera) const
{
	for (bool const complex : {true, false})
	{
		FCollisionQueryParams const query(SCENE_QUERY_STAT(CameraRecoveryPosition), complex, GetOwner());
		TArray<FOverlapResult> overlaps;
		GetWorld()->OverlapMultiByChannel(overlaps, camera, FQuat::Identity, ECC_Camera,
			FCollisionShape::MakeSphere(_safetyRadius), query);
		for (auto const& overlap : overlaps)
		{
			TObjectPtr<UPrimitiveComponent> const component = overlap.GetComponent();
			// 배경의 큰 단순 충돌 덩어리만으로 빈 통로를 막지 않는다.
			if (overlap.bBlockingHit && IsObstacle(component) && (complex || !component->IsA<UStaticMeshComponent>()))
			{
				return false;
			}
		}
	}
	return true;
}

bool UCameraOcclusionComponent::IsCameraTravelFree(FVector const& start,FVector const& end) const
{
    if (start.Equals(end,.1))
    {
        return true;
    }
    FCollisionQueryParams query(SCENE_QUERY_STAT(CameraRecoveryTravel),true,GetOwner());
    for (int32 attempt=0;attempt<4;++attempt)
    {
        FHitResult hit;
        ++_traceQueryCount;
        if (!GetWorld()->SweepSingleByChannel(hit,start,end,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(_safetyRadius),query))
        {
            return true;
        }
        TObjectPtr<UPrimitiveComponent> const component=hit.GetComponent();
        if (IsObstacle(component))
        {
            return false;
        }
        if (!IsValid(component))
        {
            return false;
        }
        query.AddIgnoredComponent(TWeakObjectPtr<UPrimitiveComponent>(component));
    }
    return false;
}

float UCameraOcclusionComponent::TraceCameraDistance(FVector const& focus, FVector const& camera, float const radius, bool const allowFade) const
{
	for (auto const& cached : _traceResults)
	{
		if (cached._focus.Equals(focus, .01) && cached._camera.Equals(camera, .01)
			&& cached._radius == radius && cached._allowFade == allowFade)
		{
			return cached._fraction;
		}
	}
	auto fraction = 1.0F;
	for (bool const complex : {true, false})
	{
		FCollisionQueryParams query(SCENE_QUERY_STAT(CameraRecoveryTrace), complex, GetOwner());
		// 투명 처리 가능한 앞쪽 대상 뒤의 벽도 검사한다.
		for (int32 attempt = 0; attempt < 8; ++attempt)
		{
			FHitResult hit;
			++_traceQueryCount;
			if (!GetWorld()->SweepSingleByChannel(hit, focus, camera, FQuat::Identity, ECC_Camera,
				FCollisionShape::MakeSphere(radius), query))
			{
				break;
			}
			TObjectPtr<UPrimitiveComponent> const primitive = hit.GetComponent();
			TObjectPtr<UMeshComponent> const mesh = Cast<UMeshComponent>(primitive);
			if (!IsValid(primitive))
			{
				break;
			}
			if (FParse::Param(FCommandLine::Get(), TEXT("CameraCollisionDiagnostics")) && GFrameCounter % 60 == 0)
			{
				UE_LOG(LogTemp, Display, TEXT("카메라 검사 대상 %s · %s · 시작 겹침 %d · 도달 %.3f"),
					*GetNameSafe(primitive->GetOwner()), complex ? TEXT("표면") : TEXT("단순 충돌"), hit.bStartPenetrating, hit.Time);
			}
			auto fadesHit = allowFade && (_fadeMode > 1.5F || _minimumOpacity < .5F)
                && SupportsFade(mesh) && !mesh->IsA<UInstancedStaticMeshComponent>();
			if (fadesHit && _fadeMode > .5F)
			{
				auto const maskFocus = GetOwner()->GetActorLocation() + FVector(0, 0, 35);
				auto const axis = maskFocus - camera;
				auto const along = FMath::Clamp(FVector::DotProduct(hit.ImpactPoint - camera, axis) / FMath::Max(1.0, axis.SizeSquared()), 0.0, 1.0);
				fadesHit = FVector::Distance(hit.ImpactPoint, camera + axis * along) < _cutoutRadius * .75;
			}
			if (!IsObstacle(primitive) || (!complex && primitive->IsA<UStaticMeshComponent>())
				|| hit.bStartPenetrating || fadesHit)
			{
				query.AddIgnoredComponent(TWeakObjectPtr<UPrimitiveComponent>(primitive));
				continue;
			}
			fraction = FMath::Min(fraction, FMath::Max(0.0F, hit.Time - 3.0F / static_cast<float>(FMath::Max(1.0, FVector::Distance(focus, camera)))));
			break;
		}
	}
	_traceResults.Add({focus, camera, radius, allowFade, fraction});
	return fraction;
}

void UCameraOcclusionComponent::UpdateVisibilityPoints()
{
	_visibilityPoints.Reset();
	TObjectPtr<ACharacter> const character = Cast<ACharacter>(GetOwner());
	if (IsValid(character) && IsValid(character->GetMesh()))
	{
		TObjectPtr<USkeletalMeshComponent> const mesh = character->GetMesh();
		if (mesh->GetBoneIndex(TEXT("Head")) != INDEX_NONE && mesh->GetBoneIndex(TEXT("Hips")) != INDEX_NONE
			&& mesh->GetBoneIndex(TEXT("LeftFoot")) != INDEX_NONE && mesh->GetBoneIndex(TEXT("RightFoot")) != INDEX_NONE)
		{
			_visibilityPoints.Add(mesh->GetBoneLocation(TEXT("Head")));
			_visibilityPoints.Add(mesh->GetBoneLocation(TEXT("Hips")) + FVector(0, 0, 15));
			_visibilityPoints.Add(mesh->GetBoneLocation(TEXT("LeftFoot")) + FVector(0, 0, 5));
			_visibilityPoints.Add(mesh->GetBoneLocation(TEXT("RightFoot")) + FVector(0, 0, 5));
			return;
		}
	}
	auto center = GetOwner()->GetActorLocation();
	auto height = IsValid(character) ? static_cast<double>(character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()) : 50.0;
	if (IsValid(character) && IsValid(character->GetMesh()) && character->GetMesh()->Bounds.BoxExtent.Z > 1)
	{
		center = character->GetMesh()->Bounds.Origin;
		height = character->GetMesh()->Bounds.BoxExtent.Z;
	}
	for (float const level : {-0.98F, 0.0F, 0.98F})
	{
		_visibilityPoints.Add(center + FVector(0, 0, height * level));
	}
}

float UCameraOcclusionComponent::EvaluateVisibility(FVector const& focus, FVector const& camera, bool const allowFade) const
{
	auto const rotation = (focus - camera).Rotation();
	auto const forward = rotation.Vector();
	auto const right = FRotationMatrix(rotation).GetUnitAxis(EAxis::Y);
	auto const up = FRotationMatrix(rotation).GetUnitAxis(EAxis::Z);
	auto const tangent = FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(_viewFov, 20.0F, 120.0F) * 0.5F));
	auto visible = 0.0F;
	for (auto const& point : _visibilityPoints)
	{
		auto const relative = point - camera;
		auto const depth = FVector::DotProduct(relative, forward);
		auto const inFrame = depth > 10 && FMath::Abs(FVector::DotProduct(relative, up)) < depth * tangent * 0.95
			&& FMath::Abs(FVector::DotProduct(relative, right)) < depth * tangent * _viewAspect * 0.95;
		if (inFrame && TraceCameraDistance(point, camera, 3, allowFade) > 0.98F)
		{
			visible += 1.0F / FMath::Max(1, _visibilityPoints.Num());
		}
	}
	return visible;
}

FVector UCameraOcclusionComponent::FindRecovery(FVector const& focus, FVector const& desired, float const minimum, bool const allowFade)
{
	auto const offset = desired - focus;
	auto const distance = FMath::Max(static_cast<double>(minimum), offset.Size());
	auto const horizontal = FVector(offset.X, offset.Y, 0).GetSafeNormal(UE_SMALL_NUMBER, -GetOwner()->GetActorForwardVector());
	auto const pitch = FMath::RadiansToDegrees(FMath::Atan2(offset.Z, offset.Size2D()));
	auto bestPosition = desired;
	auto bestScore = -100000.0F;
	_recoveryKind = NAME_None;
	auto const consider = [&](FVector const& candidate, FName const kind, float const cost)
	{
		auto const safeCandidate = KeepMinimumDistance(candidate, focus);
		if (FVector::Distance(safeCandidate, focus) + 0.1 < minimum || !IsCameraPositionFree(safeCandidate)
			|| !ProtectCharacter(safeCandidate, focus).Equals(safeCandidate, 0.1)
			|| (kind == TEXT("높은 구도") && safeCandidate.Z - _originalCameraHeight > _highViewHeight + .1))
		{
			return;
		}
		auto const visibility = EvaluateVisibility(focus, safeCandidate, allowFade);
		auto const score = visibility * 100 - cost;
		if (score > bestScore)
		{
			bestScore = score;
			bestPosition = safeCandidate;
			_recoveryKind = kind;
		}
	};
	consider(desired, TEXT("가림 유지"), 1);
	if (bestScore > 98)
	{
		return bestPosition;
	}
	if (_highViewEnabled > 0.5F)
	{
		for (float const fraction : {0.33F, 0.66F, 1.0F})
		{
			auto const angle = FMath::Lerp(pitch, FMath::Max(pitch, static_cast<double>(_highViewAngle)), fraction);
			auto const radians = FMath::DegreesToRadians(angle);
			auto const candidate = focus + horizontal * (FMath::Cos(radians) * distance) + FVector::UpVector * (FMath::Sin(radians) * distance);
			consider(candidate, TEXT("높은 구도"), 2 + 5 * fraction);
			if (bestScore > 90)
			{
				return bestPosition;
			}
		}
		// 최대 높이 안에서도 각도 후보를 확보한다.
		auto const raisedAngle = FMath::Clamp(FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp((_originalCameraHeight + _highViewHeight - focus.Z) / distance, -1.0, 1.0))), pitch, FMath::Max(pitch, static_cast<double>(_highViewAngle)));
		auto const raisedRadians = FMath::DegreesToRadians(raisedAngle);
		consider(focus + horizontal * (FMath::Cos(raisedRadians) * distance) + FVector::UpVector * (FMath::Sin(raisedRadians) * distance), TEXT("높은 구도"), 8);
		if (bestScore > 90)
		{
			return bestPosition;
		}
	}
	if (_avoidEnabled > 0.5F && _recoveryElapsed >= _avoidDelay)
	{
		for (float const fraction : {0.5F, -0.5F, 1.0F, -1.0F})
		{
			auto const candidate = focus + FQuat(FVector::UpVector, FMath::DegreesToRadians(_avoidAngle * fraction)).RotateVector(offset);
			consider(candidate, TEXT("좌우 회피"), 10 + FMath::Abs(fraction) * 5);
			if (bestScore > 80)
			{
				return bestPosition;
			}
		}
	}
	if (bestScore < -1000)
	{
		// 카메라 자리가 구조물 안이면 같은 방향의 바깥 후보를 찾는다.
		for (float const factor : {1.25F, 1.5F, 2.0F})
		{
			consider(focus + offset * factor, TEXT("안전 위치"), 30 + factor);
		}
	}
	return bestPosition;
}

FVector UCameraOcclusionComponent::ResolveCamera(FVector const& focus, FVector const& desired, float const deltaSeconds,
	bool const collision, bool const manual, float const approachSpeed, float const restoreSpeed,
	float const verticalFov, float const aspectRatio)
{
	SCOPE_CYCLE_COUNTER(STAT_CameraRecovery);
	BeginQueryFrame();
	_traceResults.Reset();
	_supportFrameCache.Reset();
	_collisionActive = collision;
	auto const dt = FMath::Max(0.0F, deltaSeconds);
	_viewFov = verticalFov;
	_viewAspect = FMath::Max(0.5F, aspectRatio);
	_collisionActive = collision;
	_manualCooldown = FMath::Max(0.0F, _manualCooldown - dt);
	if (manual)
	{
		NotifyManualControl();
	}
	auto const protectedDesired = ProtectCharacter(desired, focus);
	if (!collision)
	{
		ResetCameraState();
		_collisionActive = false;
		_resolvedCamera = protectedDesired;
		_resolvedFocus = focus;
		return protectedDesired;
	}
	auto const distance = FVector::Distance(focus, protectedDesired);
	_originalCameraHeight = protectedDesired.Z;
	UpdateVisibilityPoints();
	_minimumPcDistance = FMath::Min(static_cast<double>(_minimumDistance),
		FVector::Distance(protectedDesired, GetOwner()->GetActorLocation() + FVector(0, 0, 35)));
	auto const minimum = FMath::Min(distance, FVector::Distance(focus,
		KeepMinimumDistance(focus + (protectedDesired - focus).GetSafeNormal() * .01, focus)));
	// 최소 거리 판정은 페이드 적용 전의 실제 가림을 기준으로 한다.
	auto rawFraction = TraceCameraDistance(focus, protectedDesired, _safetyRadius, false);
	for (auto const& point : _visibilityPoints)
	{
		rawFraction = FMath::Min(rawFraction, TraceCameraDistance(point, protectedDesired, 3, false));
	}
    auto const automaticMinimum=FMath::Max(minimum,distance*.65);
	_atMinimum = rawFraction < 0.999F && rawFraction * distance <= automaticMinimum + _approachMargin;
	auto const fade = CanFadeNow();
	auto const ignoreFaded = fade && (_collisionPolicy < 0.5F || _atMinimum);
	auto fraction = TraceCameraDistance(focus, protectedDesired, _safetyRadius, ignoreFaded);
	auto approach = TraceCameraDistance(focus, protectedDesired, _safetyRadius + _approachMargin, ignoreFaded);
	for (auto const& point : _visibilityPoints)
	{
		fraction = FMath::Min(fraction, TraceCameraDistance(point, protectedDesired, 3, ignoreFaded));
	}
	approach = FMath::Min(approach, fraction);
    auto const desiredFree=IsCameraPositionFree(protectedDesired);
    auto const framingFallback=_collisionPolicy<.5F && desiredFree && _silhouetteEnabled>.5F && _silhouetteStrength>0;
    if (framingFallback)
    {
        // 카메라 자리는 안전하고 캐릭터만 가려지면 실루엣을 우선한다.
        fraction=1;
        approach=1;
    }
    auto predictionFraction=1.0F;
    if (_solverInitialized && dt>UE_SMALL_NUMBER && FVector::Distance(focus,_resolvedFocus)<500)
    {
        auto const displacement=((protectedDesired-_previousDesiredCamera)*(.35F/dt)).GetClampedToMaxSize(350);
        if (displacement.SizeSquared()>1)
        {
            ++_predictionQueryCount;
            auto const predicted=protectedDesired+displacement;
            if (!IsCameraTravelFree(protectedDesired,predicted))
            {
                auto const predictedFocus=focus+((focus-_resolvedFocus)*(.35F/dt)).GetClampedToMaxSize(350);
                predictionFraction=FMath::Min(.85F,TraceCameraDistance(predictedFocus,predicted,_safetyRadius,false));
            }
        }
    }
    auto const wantedDistance=FMath::Max(automaticMinimum,distance*FMath::Min3(fraction,approach,predictionFraction));
    auto const requestedDistance=_automaticDistance.Update(distance,wantedDistance,minimum,dt,approachSpeed,restoreSpeed);
    auto const direction=(protectedDesired-focus).GetSafeNormal();
    auto const hardBase=focus+direction*FMath::Max(minimum,distance*fraction);
    auto base=ProtectCharacter(focus+direction*requestedDistance,focus);
    auto const baseFree=IsCameraPositionFree(base);
    auto const visibility=EvaluateVisibility(focus,base,fade);
    auto const needsRecovery=!baseFree || (!framingFallback && visibility<.99F && _atMinimum);
	_recoveryElapsed = needsRecovery ? _recoveryElapsed + dt : 0;
	_searchElapsed += dt;
	_recoveryHold = FMath::Max(0.0F, _recoveryHold - dt);
	_clearElapsed = !needsRecovery ? _clearElapsed + dt : 0;
	auto const autoAllowed = !manual && _manualCooldown <= 0;
	auto const delay = _highViewEnabled > 0.5F ? _highViewDelay : _avoidDelay;
	if (needsRecovery && autoAllowed && (_recoveryElapsed >= delay || !baseFree)
		&& (_searchElapsed >= 0.1F || !_solverInitialized))
	{
		auto const candidate = FindRecovery(focus, base, minimum, fade);
		if (IsCameraPositionFree(candidate))
		{
			_recoveryOffset = candidate - base;
			_recoveryHold = _minimumHold;
		}
		_searchElapsed = 0;
	}
	else if ((!needsRecovery && _clearElapsed >= _clearDelay && _recoveryHold <= 0) || !autoAllowed)
	{
		_recoveryOffset = FVector::ZeroVector;
		_recoveryKind = NAME_None;
	}
	if (_highViewEnabled <= 0.5F && _recoveryKind == TEXT("높은 구도"))
	{
		_recoveryOffset = FVector::ZeroVector;
		_recoveryKind = NAME_None;
	}
	if (_avoidEnabled <= 0.5F && _recoveryKind == TEXT("좌우 회피"))
	{
		_recoveryOffset = FVector::ZeroVector;
		_recoveryKind = NAME_None;
	}
	auto const returning = _recoveryOffset.IsNearlyZero();
	auto const transition = returning ? _returnTime : _transitionTime;
	auto const transitionAlpha = dt > 0 ? 1 - FMath::Exp(-4.6F * dt / FMath::Max(0.05F, transition)) : 1.0F;
	if (returning && dt > 0)
	{
		if (_offsetReturnElapsed < 0)
		{
			_offsetReturnStart = _transitionOffset;
			_offsetReturnElapsed = 0;
		}
		_offsetReturnElapsed += dt;
		auto const progress = FMath::Clamp(_offsetReturnElapsed / FMath::Max(.05F, _returnTime), 0.0F, 1.0F);
		auto const smooth = progress * progress * (3 - 2 * progress);
		_transitionOffset = _offsetReturnStart * (1 - smooth);
	}
	else
	{
		_offsetReturnElapsed = -1;
		_transitionOffset = FMath::Lerp(_transitionOffset, _recoveryOffset, transitionAlpha);
	}
	auto result = ProtectCharacter(base + _transitionOffset, focus);
	if (_solverInitialized && dt > 0 && _recoveryKind == TEXT("좌우 회피"))
	{
		auto const baseYaw = (base - focus).Rotation().Yaw;
		auto const previousYaw = FMath::Clamp(FMath::FindDeltaAngleDegrees(baseYaw, (_resolvedCamera - _resolvedFocus).Rotation().Yaw), -static_cast<double>(_avoidAngle), static_cast<double>(_avoidAngle));
		auto const desiredRotation = (result - focus).Rotation();
		auto const desiredYaw = FMath::Clamp(FMath::FindDeltaAngleDegrees(baseYaw, desiredRotation.Yaw), -static_cast<double>(_avoidAngle), static_cast<double>(_avoidAngle));
		auto const yaw = FMath::FInterpConstantTo(previousYaw, desiredYaw, static_cast<double>(dt), static_cast<double>(_avoidSpeed));
		result = focus + FRotator(desiredRotation.Pitch, baseYaw + yaw, 0).Vector() * FVector::Distance(result, focus);
	}
	result = ProtectCharacter(KeepMinimumDistance(result, focus), focus);
	if (FVector::Distance(result, focus) < minimum)
	{
		result = focus + (result - focus).GetSafeNormal() * minimum;
	}
	result = ProtectCharacter(KeepMinimumDistance(result, focus), focus);
    auto const previousCamera=_resolvedCamera+focus-_resolvedFocus;
    auto const crossed=_solverInitialized && dt>0 && FVector::Distance(focus,_resolvedFocus)<500 && !IsCameraTravelFree(previousCamera,result);
    auto const emergency=!IsCameraPositionFree(result) || crossed;
	if (emergency)
	{
        // 실제 카메라 접촉·관통 위험에서만 안전 위치를 우선한다.
        ++_collisionEmergencyCount;
		auto const target = ProtectCharacter(KeepMinimumDistance(hardBase + _recoveryOffset, focus), focus);
		if (IsCameraPositionFree(target))
		{
			result = target;
		}
		else if (IsCameraPositionFree(protectedDesired))
		{
			result = protectedDesired;
		}
		else if (_solverInitialized)
		{
			auto const previous = ProtectCharacter(KeepMinimumDistance(_resolvedCamera + focus - _resolvedFocus, focus), focus);
			if (IsCameraPositionFree(previous))
			{
				result = previous;
			}
		}
		if (!IsCameraPositionFree(result))
		{
			for (float const factor : {1.25F, 1.5F, 2.0F, 3.0F, 4.0F})
			{
				auto const outside = ProtectCharacter(focus + (protectedDesired - focus) * factor, focus);
				if (IsCameraPositionFree(outside))
				{
					result = outside;
					_recoveryKind = TEXT("안전 위치");
					break;
				}
			}
		}
	}
    if (emergency)
    {
        _automaticDistance.RebaseAfterSafety(distance,FVector::Distance(result,focus));
    }
    _previousDesiredCamera=protectedDesired;
	_limitedView = EvaluateVisibility(focus, result, fade) < .99F || !IsCameraPositionFree(result);
	_resolvedCamera = result;
	_resolvedFocus = focus;
	_distanceRecovery = FVector::Distance(result, focus) < distance - .1;
	_requestedDistance = distance;
	_solverInitialized = true;
	if (FParse::Param(FCommandLine::Get(), TEXT("CameraCollisionDiagnostics")))
	{
		auto const diagnostic = FString::Printf(TEXT("원래 %.0f / 실제 %.0f cm · 자동 당김 %.1f%% · 예고 %.2f · 긴급 %d · 최소 도달 %d · %s"),distance,
            FVector::Distance(focus,result),_automaticDistance.GetAmount()*100,predictionFraction,emergency,_atMinimum,*_recoveryKind.ToString());
		if (diagnostic != _collisionDiagnostic)
		{
			_collisionDiagnostic = diagnostic;
			UE_LOG(LogTemp, Display, TEXT("카메라 충돌: %s"), *diagnostic);
		}
	}
	return result;
}
