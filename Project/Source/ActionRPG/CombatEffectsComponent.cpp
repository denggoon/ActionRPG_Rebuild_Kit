#include "CombatEffectsComponent.h"
#include "CharacterAttackSet.h"
#include "CharacterGuardComponent.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"

namespace
{
	constexpr float TrailLifetime = 0.10F;
	constexpr float ImpactLifetime = 0.65F;
	constexpr int32 MaximumSamples = 24;
	constexpr int32 MaximumImpacts = 4;

	struct FEffectGeometry
	{
		TArray<FVector> _vertices;
		TArray<int32> _triangles;
		TArray<FVector2D> _uv;
		TArray<FLinearColor> _colors;

		void Quad(FVector const& a, FVector const& b, FVector const& c, FVector const& d,
			FLinearColor const& start, FLinearColor const& end)
		{
			auto const index = _vertices.Num();
			_vertices.Append({a, b, c, d});
			_triangles.Append({index, index + 1, index + 2, index, index + 2, index + 3});
			_uv.Append({FVector2D(0, 0), FVector2D(0, 1), FVector2D(1, 1), FVector2D(1, 0)});
			_colors.Append({start, start, end, end});
		}

		void Apply(UProceduralMeshComponent& mesh, int32 const section) const
		{
			if (_vertices.IsEmpty())
			{
				mesh.ClearMeshSection(section);
				return;
			}
			mesh.CreateMeshSection_LinearColor(section, _vertices, _triangles, {}, _uv, _colors, {}, false);
		}
	};
}

UCombatEffectsComponent::UCombatEffectsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCombatEffectsComponent::Initialize(ACharacter& character, UCharacterAttackSet const& settings)
{
	_character = &character;
	_guard = character.FindComponentByClass<UCharacterGuardComponent>();
	_impactForwardOffset = settings._groundImpactForwardOffset * character.GetMesh()->GetComponentScale().GetAbsMax();
	_mesh = NewObject<UProceduralMeshComponent>(&character, TEXT("CombatEffectGeometry"));
	character.AddInstanceComponent(_mesh);
	_mesh->SetupAttachment(character.GetRootComponent());
	_mesh->SetAbsolute(true, true, true);
	_mesh->SetWorldTransform(FTransform::Identity);
	_mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	_mesh->SetCastShadow(false);
	_mesh->SetReceivesDecals(false);
	_mesh->RegisterComponent();
	_mesh->SetMaterial(0, settings._attackGlowMaterial);
	_mesh->SetMaterial(1, settings._attackGlowMaterial);
	_mesh->SetMaterial(2, settings._attackDustMaterial);
	_mesh->SetMaterial(3, settings._attackImpactMaterial);
	_mesh->SetMaterial(4, settings._attackGlowMaterial);
	_materialsReady = IsValid(settings._attackGlowMaterial) && IsValid(settings._attackDustMaterial) && IsValid(settings._attackImpactMaterial);
}

bool UCombatEffectsComponent::AreMaterialsReady() const
{
	return _materialsReady;
}

void UCombatEffectsComponent::SetSwingActive(bool const active)
{
	if (!_materialsReady)
	{
		return;
	}
	if (active && !_swingActive)
	{
		++_swingCount;
	}
	_swingActive = active;
	if (!active)
	{
		_sampling = false;
	}
}

void UCombatEffectsComponent::PlayGroundImpact(float const strength)
{
	if (!_character.IsValid() || !_materialsReady)
	{
		return;
	}
	auto const& character = *_character;
	auto const foot = character.GetActorLocation() - FVector(0, 0, character.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	auto const& floor = character.GetCharacterMovement()->CurrentFloor;
	if (!floor.IsWalkableFloor())
	{
		return;
	}
	auto const normal = floor.HitResult.ImpactNormal.GetSafeNormal();
	// CharacterMovement가 찾은 바닥을 사용해 다른 지형의 충돌면을 피한다.
	auto const strikePoint = foot + character.GetActorForwardVector() * _impactForwardOffset;
	auto const contact = FVector::PointPlaneProject(strikePoint, floor.HitResult.ImpactPoint, normal);
#if WITH_EDITOR
	// 캐릭터 발 위치와 착지면의 높이 차이를 로그에 기록한다.
	FCollisionQueryParams query;
	query.AddIgnoredActor(&character);
	FHitResult previousHit;
	auto const previousTarget = foot + character.GetActorForwardVector() * 65.0F;
	if (GetWorld()->LineTraceSingleByChannel(previousHit, previousTarget + FVector(0, 0, 100), previousTarget - FVector(0, 0, 160), ECC_Visibility, query))
	{
		UE_LOG(LogTemp, Verbose, TEXT("착지 충격 지면 비교: 기존 높이 %.2f, 착지면 높이 %.2f, 기존 대상 %s"),
			previousHit.ImpactPoint.Z, contact.Z, *GetNameSafe(previousHit.GetActor()));
	}
#endif
	if (_impacts.Num() >= MaximumImpacts)
	{
		_impacts.RemoveAt(0);
	}
	_lastImpactLocation = contact + normal * 2.0F;
	_impacts.Add({_lastImpactLocation, FRotationMatrix::MakeFromZ(normal).ToQuat(), strength, 0.0F});
	++_impactCount;
}

void UCombatEffectsComponent::UpdateKickEffects(float const delta)
{
	constexpr float lifetime = .13F;
	auto const stage = _guard.IsValid() ? _guard->GetKickStage() : 0;
	auto const progress = _guard.IsValid() ? _guard->GetKickProgress() : 0.0F;
	if (stage == 0 && _lastKickStage == 0 && _kickSamples.IsEmpty() && _kickBursts.IsEmpty() && _kickVertexCount == 0)
	{
		return;
	}
	for (auto& sample : _kickSamples)
	{
		sample._age += delta;
	}
	for (auto& burst : _kickBursts)
	{
		burst._age += delta;
	}
	_kickSamples.RemoveAll([](FKickSample const& sample) { return sample._age >= lifetime; });
	_kickBursts.RemoveAll([](FKickBurst const& burst) { return burst._age >= .16F; });
	if (stage != _lastKickStage)
	{
		_kickSamples.Reset();
		_kickBurstPlayed = false;
		_lastKickStage = stage;
	}
	if (_character.IsValid() && stage > 0)
	{
		auto const mesh = _character->GetMesh();
		auto const scale = static_cast<float>(mesh->GetComponentScale().GetAbsMax());
		auto const foot = mesh->GetSocketLocation(stage == 1 ? TEXT("RightFoot") : TEXT("LeftFoot"));
		auto const hip = mesh->GetSocketLocation(TEXT("Hips"));
		if (stage == 1 && progress >= .25F && progress <= .57F)
		{
			auto const radial = (foot - hip).GetSafeNormal();
			auto const outer = foot + radial * (5 * scale);
			if (_kickSamples.IsEmpty() || FVector::DistSquared(_kickSamples.Last()._outer, outer) > FMath::Square(scale))
			{
				if (_kickSamples.IsEmpty())
				{
					++_kickTrailCount;
				}
				if (_kickSamples.Num() >= 18)
				{
					_kickSamples.RemoveAt(0);
				}
				_kickSamples.Add({foot - radial * (10 * scale), outer, 0});
			}
		}
		if (stage == 2 && progress >= .43F && progress <= .65F && !_kickBurstPlayed)
		{
			// 발끝에서 수평으로 짧게 뻗고 월드 공간에서 사라진다.
			auto const direction = (foot - hip).GetSafeNormal2D();
			if (!direction.IsNearlyZero())
			{
				_kickBursts.Add({foot, direction, scale, 0});
				_kickBurstPlayed = true;
				++_kickBurstCount;
			}
		}
	}
	FEffectGeometry geometry;
	for (int32 index = 1; index < _kickSamples.Num(); ++index)
	{
		auto const& previous = _kickSamples[index - 1];
		auto const& current = _kickSamples[index];
		auto const a = FMath::Square(1 - previous._age / lifetime) * .55F;
		auto const b = FMath::Square(1 - current._age / lifetime) * .55F;
		geometry.Quad(previous._inner, previous._outer, current._outer, current._inner,
			FLinearColor(.65F, .85F, 1, a), FLinearColor(.85F, .95F, 1, b));
		geometry.Quad(FMath::Lerp(previous._outer, previous._inner, .1F), previous._outer,
			current._outer, FMath::Lerp(current._outer, current._inner, .1F),
			FLinearColor(1, 1, 1, a), FLinearColor(1, 1, 1, b));
	}
	for (auto const& burst : _kickBursts)
	{
		auto const t = FMath::Clamp(burst._age / .16F, 0.0F, 1.0F);
		auto const alpha = FMath::Square(1 - t) * .7F;
		auto const rotation = FRotationMatrix::MakeFromX(burst._direction);
		auto const side = rotation.GetUnitAxis(EAxis::Y);
		auto const up = rotation.GetUnitAxis(EAxis::Z);
		auto const origin = burst._position + burst._direction * (t * 12 * burst._scale);
		auto const length = (30 + t * 20) * burst._scale;
		// 두 교차 면으로 높은 사선과 측면에서도 방향을 읽을 수 있게 한다.
		for (auto const& across : {side, up})
		{
			auto const width = (4 - t * 2) * burst._scale;
			geometry.Quad(origin - across * width, origin + across * width,
				origin + burst._direction * length + across * .2F * burst._scale,
				origin + burst._direction * length - across * .2F * burst._scale,
				FLinearColor(.75F, .9F, 1, alpha), FLinearColor(1, 1, 1, 0));
		}
		for (int32 index = 0; index < 6; ++index)
		{
			auto const angle = index * PI / 3;
			auto const radial = side * FMath::Cos(angle) + up * FMath::Sin(angle);
			auto const end = origin + burst._direction * (length * .55F) + radial * ((7 + 10 * t) * burst._scale);
			auto const thin = FVector::CrossProduct(radial, burst._direction) * (.7F * burst._scale);
			geometry.Quad(origin - thin, origin + thin, end + thin * .1F, end - thin * .1F,
				FLinearColor(.75F, .9F, 1, alpha), FLinearColor(1, 1, 1, 0));
		}
	}
	auto const hadGeometry = _kickVertexCount > 0;
	_kickVertexCount = geometry._vertices.Num();
	if (_kickVertexCount > 0 || hadGeometry)
	{
		geometry.Apply(*_mesh, 4);
	}
}

void UCombatEffectsComponent::UpdateEffects(FTransform const& weapon, float const delta)
{
	if (!IsValid(_mesh) || !_materialsReady)
	{
		return;
	}
	UpdateKickEffects(delta);
	if (!_hasGeometry && !_swingActive && _samples.IsEmpty() && _impacts.IsEmpty())
	{
		return;
	}
	for (auto& sample : _samples)
	{
		sample._age += delta;
	}
	_samples.RemoveAll([](FBladeSample const& sample) { return sample._age >= TrailLifetime; });
	if (_swingActive)
	{
		auto const base = weapon.TransformPosition(FVector(0, 0, 65));
		auto const tip = weapon.TransformPosition(FVector(0, 0, 145));
		if (!_sampling)
		{
			// 이전 공격의 궤적이 다음 공격까지 이어지지 않도록 끊는다.
			_samples.Reset();
			_sampling = true;
		}
		if (_samples.IsEmpty() || FVector::DistSquared(_samples.Last()._tip, tip) > 4.0F)
		{
			if (_samples.Num() >= MaximumSamples)
			{
				_samples.RemoveAt(0);
			}
			_samples.Add({base, tip, 0.0F});
		}
	}
	FEffectGeometry trail;
	for (int32 index = 1; index < _samples.Num(); ++index)
	{
		auto const& previous = _samples[index - 1];
		auto const& current = _samples[index];
		auto const previousOpacity = FMath::Square(1.0F - previous._age / TrailLifetime) * 0.42F;
		auto const currentOpacity = FMath::Square(1.0F - current._age / TrailLifetime) * 0.42F;
		trail.Quad(previous._base, previous._tip, current._tip, current._base,
			FLinearColor(0.75F, 0.46F, 0.12F, previousOpacity), FLinearColor(1.0F, 0.78F, 0.38F, currentOpacity));
		// 흰색 검 끝 궤적과 금색 면 궤적을 따로 표시한다.
		auto const previousInner = FMath::Lerp(previous._tip, previous._base, 0.055F);
		auto const currentInner = FMath::Lerp(current._tip, current._base, 0.055F);
		trail.Quad(previousInner, previous._tip, current._tip, currentInner,
			FLinearColor(1, 1, 0.9F, previousOpacity), FLinearColor(1, 1, 0.9F, currentOpacity));
	}
	trail.Apply(*_mesh, 0);
	for (auto& impact : _impacts)
	{
		impact._age += delta;
	}
	_impacts.RemoveAll([](FImpact const& impact) { return impact._age >= ImpactLifetime; });
	FEffectGeometry glow;
	FEffectGeometry dust;
	FEffectGeometry flash;
	TObjectPtr<APlayerController> const controller = GetWorld()->GetFirstPlayerController();
	auto const cameraRotation = IsValid(controller) && IsValid(controller->PlayerCameraManager)
		? controller->PlayerCameraManager->GetCameraRotation().Quaternion() : FQuat::Identity;
	auto const cameraRight = cameraRotation.GetAxisY();
	auto const cameraUp = cameraRotation.GetAxisZ();
	for (auto const& impact : _impacts)
	{
		auto const age = impact._age;
		auto const transform = FTransform(impact._rotation, impact._position);
		if (age < 0.38F)
		{
			auto const opacity = FMath::Square(1.0F - age / 0.38F);
			auto const radius = (22.0F + 180.0F * FMath::Sqrt(age / 0.38F)) * impact._strength;
			for (int32 index = 0; index < 64; ++index)
			{
				auto const a = index * 2.0F * PI / 64.0F;
				auto const b = (index + 1) * 2.0F * PI / 64.0F;
				auto const inner = radius - 8.0F;
				auto const outer = radius + 8.0F;
				glow.Quad(transform.TransformPosition(FVector(FMath::Cos(a) * inner, FMath::Sin(a) * inner, 0)),
					transform.TransformPosition(FVector(FMath::Cos(a) * outer, FMath::Sin(a) * outer, 0)),
					transform.TransformPosition(FVector(FMath::Cos(b) * outer, FMath::Sin(b) * outer, 0)),
					transform.TransformPosition(FVector(FMath::Cos(b) * inner, FMath::Sin(b) * inner, 0)),
					FLinearColor(1, 0.65F, 0.22F, opacity), FLinearColor(1, 0.65F, 0.22F, opacity));
			}
		}
		if (age < 0.12F)
		{
			auto const size = (28.0F + age * 240.0F) * impact._strength;
			auto const color = FLinearColor(1, 0.92F, 0.64F, 1.0F - age / 0.12F);
			flash.Quad(transform.TransformPosition(FVector(-size, -size, 1)), transform.TransformPosition(FVector(-size, size, 1)),
				transform.TransformPosition(FVector(size, size, 1)), transform.TransformPosition(FVector(size, -size, 1)), color, color);
		}
		for (int32 index = 0; index < 14; ++index)
		{
			auto const angle = index * 2.399963F;
			auto const direction = FVector(FMath::Cos(angle), FMath::Sin(angle), 0);
			auto const radius = (18.0F + age * (105.0F + index % 4 * 20.0F)) * impact._strength;
			auto const position = transform.TransformPosition(direction * radius + FVector(0, 0, 18.0F + age * 70.0F));
			auto const size = (18.0F + age * 48.0F) * impact._strength;
			auto const alpha = FMath::Sin(FMath::Clamp(age / 0.08F, 0.0F, 1.0F) * HALF_PI) * FMath::Square(1.0F - age / ImpactLifetime) * 0.60F;
			auto const color = FLinearColor(0.42F, 0.33F, 0.22F, alpha);
			dust.Quad(position - cameraRight * size - cameraUp * size, position - cameraRight * size + cameraUp * size,
				position + cameraRight * size + cameraUp * size, position + cameraRight * size - cameraUp * size, color, color);
			if (age < 0.45F)
			{
				auto const particle = transform.TransformPosition(direction * (20.0F + age * (170.0F + index % 3 * 65.0F)) + FVector(0, 0, age * 210.0F - age * age * 360.0F));
				auto const velocity = impact._rotation.RotateVector(direction * 200.0F + FVector(0, 0, 210.0F - age * 720.0F)).GetSafeNormal();
				auto const sparkColor = FLinearColor(1, 0.68F, 0.22F, FMath::Square(1.0F - age / 0.45F));
				glow.Quad(particle - cameraRight * 1.2F, particle + cameraRight * 1.2F,
					particle + velocity * 13.0F + cameraRight * 0.3F, particle + velocity * 13.0F - cameraRight * 0.3F, sparkColor, sparkColor);
			}
		}
	}
	glow.Apply(*_mesh, 1);
	dust.Apply(*_mesh, 2);
	flash.Apply(*_mesh, 3);
	_hasGeometry = !_samples.IsEmpty() || !_impacts.IsEmpty();
}
