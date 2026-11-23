#include "WeaponPresentationComponent.h"
#include "CharacterLocomotionAnimInstance.h"
#include "WeaponGripCalibration.h"
#include "CharacterAttackSet.h"
#include "CombatEffectsComponent.h"
#include "CombatHitDetectionComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "TimerManager.h"

UWeaponPresentationComponent::UWeaponPresentationComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UWeaponPresentationComponent::Initialize(ACharacter& character, UCharacterAttackSet& settings)
{
	_character = &character;
	_hitDetection = character.FindComponentByClass<UCombatHitDetectionComponent>();
	_settings = &settings;
	_effects = NewObject<UCombatEffectsComponent>(&character);
	character.AddInstanceComponent(_effects);
	_effects->RegisterComponent();
	_effects->Initialize(character, settings);
	_weapon = NewObject<UStaticMeshComponent>(&character, TEXT("SummonedWeapon"));
	character.AddInstanceComponent(_weapon);
	_weapon->SetupAttachment(character.GetRootComponent());
	_weapon->SetAbsolute(true, true, true);
	_weapon->SetStaticMesh(settings._weaponMesh);
	_weapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	_weapon->SetGenerateOverlapEvents(false);
	_weapon->RegisterComponent();
	_weapon->SetVisibility(false);
	for (int32 index = 0; index < _weapon->GetNumMaterials(); ++index)
	{
		_materials.Add(_weapon->CreateDynamicMaterialInstance(index));
	}
	_sparks = NewObject<UInstancedStaticMeshComponent>(&character, TEXT("WeaponSparks"));
	character.AddInstanceComponent(_sparks);
	_sparks->SetupAttachment(_weapon);
	_sparks->SetStaticMesh(settings._sparkMesh);
	_sparks->SetMaterial(0, settings._sparkMaterial);
	_sparks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	_sparks->SetCastShadow(false);
	_sparks->RegisterComponent();
	for (int32 index = 0; index < 24; ++index)
	{
		auto const angle = index * 2.399963F;
		_sparkSeeds.Add(FVector(FMath::Cos(angle), FMath::Sin(angle), (index % 5 - 2) * 0.25F));
		_sparks->AddInstance(FTransform(FVector::ZeroVector));
	}
	_sparks->SetVisibility(false);
	_flash = NewObject<UPointLightComponent>(&character, TEXT("WeaponFlash"));
	character.AddInstanceComponent(_flash);
	_flash->SetupAttachment(_weapon);
	_flash->SetRelativeLocation(FVector(0.0F, 0.0F, 35.0F));
	_flash->SetLightColor(FLinearColor(1.0F, 0.72F, 0.24F));
	_flash->SetAttenuationRadius(150.0F);
	_flash->SetCastShadows(false);
	_flash->SetIntensity(0.0F);
	_flash->RegisterComponent();
	FTimerManagerTimerParameters parameters;
	parameters.bLoop = true;
	parameters.bMaxOncePerFrame = true;
	GetWorld()->GetTimerManager().SetTimer(_updateTimer, this, &UWeaponPresentationComponent::UpdatePresentation, 1.0F / 120.0F, parameters);
}

void UWeaponPresentationComponent::EndPlay(EEndPlayReason::Type const reason)
{
	GetWorld()->GetTimerManager().ClearTimer(_updateTimer);
	Super::EndPlay(reason);
}

void UWeaponPresentationComponent::SetCharacterSettings(UCharacterAttackSet& settings)
{
	Dismiss();
	_settings = &settings;
	if (IsValid(_weapon))
	{
		_weapon->SetStaticMesh(settings._weaponMesh);
	}
}

void UWeaponPresentationComponent::Summon()
{
	_targetVisibility = 1.0F;
	_flashAge = 0.0F;
	UpdateGrip();
	_weapon->SetVisibility(true);
}

void UWeaponPresentationComponent::Dismiss()
{
	SetSwingActive(false);
	_targetVisibility = 0.0F;
	_flashAge = 0.0F;
}

void UWeaponPresentationComponent::SetSwingActive(bool const active)
{
	if (IsValid(_effects))
	{
		_effects->SetSwingActive(active);
	}
}

void UWeaponPresentationComponent::PlayGroundImpact(float const strength)
{
	if (IsValid(_effects))
	{
		_effects->PlayGroundImpact(strength);
	}
}

void UWeaponPresentationComponent::UpdateGrip()
{
	if (!_character.IsValid())
	{
		return;
	}
	TObjectPtr<USkeletalMeshComponent> const mesh = _character->GetMesh();
	auto const right = mesh->GetSocketLocation(_settings->_rightHandBone);
	auto const left = mesh->GetSocketLocation(_settings->_leftHandBone);
	auto const palmOffset = _settings->_palmOffset * mesh->GetComponentScale().GetAbsMax();
	auto const rightPalm = right + (right - mesh->GetSocketLocation(_settings->_rightForearmBone)).GetSafeNormal() * palmOffset;
	auto const leftPalm = left + (left - mesh->GetSocketLocation(_settings->_leftForearmBone)).GetSafeNormal() * palmOffset;
	auto const bladeAxis = (rightPalm - leftPalm).GetSafeNormal();
	if (!bladeAxis.IsNearlyZero())
	{
		auto const rotation = FRotationMatrix::MakeFromZX(bladeAxis, mesh->GetSocketQuaternion(_settings->_rightHandBone).GetAxisX()).ToQuat();
		// 월드 좌표로 갱신하는 검에도 메시 배율을 전달해 손과 검의 비율을 유지한다.
		auto transform = FTransform(rotation, rightPalm, mesh->GetComponentScale());
		TObjectPtr<UCharacterLocomotionAnimInstance> const animation = Cast<UCharacterLocomotionAnimInstance>(mesh->GetAnimInstance());
		if (IsValid(animation) && animation->_guardGripAlpha > UE_SMALL_NUMBER)
		{
			auto const hand = mesh->GetSocketTransform(_settings->_rightHandBone);
			auto const axis = hand.GetRotation().RotateVector(_settings->_rightGripAxis).GetSafeNormal();
			auto const palm = hand.TransformPosition(_settings->_rightPalmLocal);
			auto const guardRotation = FRotationMatrix::MakeFromZX(axis, hand.GetRotation().RotateVector(_settings->_gripForward)).ToQuat();
			auto const origin = palm - axis * WeaponGripCalibration::RightHandleHeight * mesh->GetComponentScale().GetAbsMax();
			auto const grip = FTransform(guardRotation, origin, mesh->GetComponentScale());
			transform.Blend(transform, grip, animation->_guardGripAlpha);
		}
		_weapon->SetWorldTransform(transform);
	}
}

bool UWeaponPresentationComponent::GetBladeSegment(FVector& base, FVector& tip) const
{
	if (!IsValid(_weapon))
	{
		return false;
	}
	auto const transform = _weapon->GetComponentTransform();
	// 검 모델의 날은 손잡이 위 12cm부터 시작한다. 날 전체를 추적해 근접 사각을 없앤다.
	base = transform.TransformPosition(FVector(0, 0, 12));
	tip = transform.TransformPosition(FVector(0, 0, 145));
	return true;
}

bool UWeaponPresentationComponent::GetGroundImpactPoint(FVector& point) const
{
	if (!_character.IsValid() || !IsValid(_settings))
	{
		return false;
	}
	auto const& character = *_character;
	auto const& floor = character.GetCharacterMovement()->CurrentFloor;
	if (!floor.IsWalkableFloor())
	{
		return false;
	}
	auto const foot = character.GetActorLocation() - FVector(0, 0, character.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	auto const offset = _settings->_groundImpactForwardOffset * character.GetMesh()->GetComponentScale().GetAbsMax();
	point = FVector::PointPlaneProject(foot + character.GetActorForwardVector() * offset,
		floor.HitResult.ImpactPoint, floor.HitResult.ImpactNormal);
	return true;
}

void UWeaponPresentationComponent::UpdatePresentation()
{
	if (!IsValid(_weapon) || !IsValid(_settings))
	{
		return;
	}
	auto const delta = GetWorld()->GetDeltaSeconds();
	_flashAge += delta;
	auto const duration = _targetVisibility > 0.0F ? _settings->_summonDuration : _settings->_dismissDuration;
	_visibility = FMath::FInterpConstantTo(_visibility, _targetVisibility, delta, 1.0F / FMath::Max(duration, 0.01F));
	if (_targetVisibility > 0.0F)
	{
		UpdateGrip();
	}
	// 무기 타이머는 이동과 본 갱신 뒤 실행되므로, 화면에 표시한 검 위치로 판정한다.
	if (_hitDetection.IsValid())
	{
		_hitDetection->UpdateHitDetection();
	}
	auto const flash = FMath::Max(0.0F, 1.0F - _flashAge / 0.2F);
	for (auto const& material : _materials)
	{
		if (IsValid(material))
		{
			material->SetScalarParameterValue(TEXT("Visibility"), _visibility);
			material->SetScalarParameterValue(TEXT("FlashStrength"), flash * 6.0F);
		}
	}
	_weapon->SetVisibility(_visibility > 0.0F);
	_effects->UpdateEffects(_weapon->GetComponentTransform(), delta);
	_sparks->SetVisibility(flash > 0.0F);
	_flash->SetIntensity(flash * 2000.0F);
	if (flash > 0.0F)
	{
		for (int32 index = 0; index < _sparkSeeds.Num(); ++index)
		{
			auto const offset = _sparkSeeds[index] * (5.0F + _flashAge * 140.0F) + FVector(0.0F, 0.0F, (index * 47) % 140 - 20);
			_sparks->UpdateInstanceTransform(index, FTransform(FQuat::Identity, offset, FVector(0.015F * flash)), false, index == _sparkSeeds.Num() - 1, true);
		}
	}
}
