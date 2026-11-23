#include "CharacterGarmentContactComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"

UCharacterGarmentContactComponent::UCharacterGarmentContactComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCharacterGarmentContactComponent::BeginPlay()
{
	Super::BeginPlay();
	_mesh = GetOwner()->FindComponentByClass<USkeletalMeshComponent>();
}

void UCharacterGarmentContactComponent::UpdateContact() const
{
	if (!IsValid(_mesh) || _upperLegBones.Num() != 2 || _lowerLegBones.Num() != 2 || _footBones.Num() != 2)
	{
		return;
	}
	auto const scale = _mesh->GetComponentScale().GetAbsMax();
	auto const forward = GetOwner()->GetActorForwardVector();
	for (int32 side = 0; side < 2; ++side)
	{
		if (_mesh->GetBoneIndex(_upperLegBones[side]) == INDEX_NONE ||
			_mesh->GetBoneIndex(_lowerLegBones[side]) == INDEX_NONE || _mesh->GetBoneIndex(_footBones[side]) == INDEX_NONE)
		{
			return;
		}
		auto const hip = _mesh->GetSocketLocation(_upperLegBones[side]);
		auto const knee = _mesh->GetSocketLocation(_lowerLegBones[side]);
		auto const foot = _mesh->GetSocketLocation(_footBones[side]);
		auto const index = side * 16;
		_mesh->SetCustomPrimitiveDataVector4(index, FVector4(hip, _upperLegRadius * scale));
		_mesh->SetCustomPrimitiveDataVector4(index + 4, FVector4(knee, side == 0 ? forward.X : forward.Z));
		_mesh->SetCustomPrimitiveDataVector4(index + 8, FVector4(knee, _lowerLegRadius * scale));
		_mesh->SetCustomPrimitiveDataVector4(index + 12, FVector4(foot, side == 0 ? forward.Y : 0.0));
	}
}
