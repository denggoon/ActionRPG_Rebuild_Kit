#include "WeaponGripEditorLibrary.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshModel.h"
#include "Rendering/SkeletalMeshLODModel.h"
#include "Misc/FileHelper.h"
#include "Animation/MorphTarget.h"
#include "WeaponGripCalibration.h"
#include "SkeletalMeshAttributes.h"
#include "Animation/AnimBlueprint.h"
#include "AnimGraphNode_GarmentHinge.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"

bool UWeaponGripEditorLibrary::ConnectGrip(TSoftObjectPtr<UAnimBlueprint> blueprint)
{
	TObjectPtr<UAnimBlueprint> const target = blueprint.LoadSynchronous();
	if (!IsValid(target))
	{
		return false;
	}
	for (auto const& graph : target->FunctionGraphs)
	{
		for (auto const& item : graph->Nodes)
		{
			TObjectPtr<UAnimGraphNode_GarmentHinge> const node = Cast<UAnimGraphNode_GarmentHinge>(item);
			if (!IsValid(node))
			{
				continue;
			}
			node->ReconstructNode();
			auto& pin = *node->FindPinChecked(TEXT("_weaponGripAlpha"));
			if (pin.LinkedTo.IsEmpty())
			{
				TObjectPtr<UK2Node_VariableGet> const value = NewObject<UK2Node_VariableGet>(graph);
				graph->AddNode(value, false, false);
				value->CreateNewGuid();
				value->PostPlacedNewNode();
				value->VariableReference.SetSelfMember(TEXT("_guardGripAlpha"));
				value->AllocateDefaultPins();
				value->FindPinChecked(TEXT("_guardGripAlpha"))->MakeLinkTo(&pin);
			}
			FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(target);
			FKismetEditorUtilities::CompileBlueprint(target);
			target->MarkPackageDirty();
			return target->Status != BS_Error;
		}
	}
	return false;
}

bool UWeaponGripEditorLibrary::BuildGripMorph(TSoftObjectPtr<USkeletalMesh> mesh)
{
	TObjectPtr<USkeletalMesh> const target = mesh.LoadSynchronous();
	if (!IsValid(target) || !target->GetImportedModel())
	{
		return false;
	}
	auto const& skeleton = target->GetRefSkeleton();
	TArray<FTransform> reference;
	for (int32 index = 0; index < skeleton.GetNum(); ++index)
	{
		auto const parent = skeleton.GetParentIndex(index);
		reference.Add(parent == INDEX_NONE ? skeleton.GetRefBonePose()[index] : skeleton.GetRefBonePose()[index] * reference[parent]);
	}
	TObjectPtr<UMorphTarget> morph = target->FindMorphTarget(WeaponGripCalibration::MorphName);
	if (!IsValid(morph))
	{
		morph = NewObject<UMorphTarget>(target, WeaponGripCalibration::MorphName, RF_Public);
	}
	morph->BaseSkelMesh = target;
	morph->EmptyMorphLODModels();
	auto const smooth = [](double const begin, double const end, double const value)
	{
		auto const t = FMath::Clamp((value - begin) / (end - begin), 0.0, 1.0);
		return t * t * (3.0 - 2.0 * t);
	};
	for (int32 lodIndex = 0; lodIndex < target->GetImportedModel()->LODModels.Num(); ++lodIndex)
	{
		if (!target->HasMeshDescription(lodIndex))
		{
			target->GetLODInfo(lodIndex)->ReductionSettings.bRemapMorphTargets = true;
			continue;
		}
		auto& description = *target->GetMeshDescription(lodIndex);
		FSkeletalMeshAttributes attributes(description);
		attributes.RegisterMorphTargetAttribute(WeaponGripCalibration::MorphName, false);
		auto positions = attributes.GetVertexPositions();
		auto const weights = attributes.GetVertexSkinWeights();
		auto morphPositions = attributes.GetVertexMorphPositionDelta(WeaponGripCalibration::MorphName);
		int32 changed = 0;
		for (auto const vertex : description.Vertices().GetElementIDs())
		{
			auto const position = FVector(positions[vertex]);
			FVector delta = FVector::ZeroVector;
			for (FName const name : {FName(TEXT("LeftHand")), FName(TEXT("RightHand"))})
			{
				auto const bone = skeleton.FindBoneIndex(name);
				float weight = 0;
				for (auto const influence : weights.Get(vertex))
				{
					if (influence.GetBoneIndex() == bone)
					{
						weight += influence.GetWeight();
					}
				}
				if (weight < .01F)
				{
					continue;
				}
				auto const left = name == FName(TEXT("LeftHand"));
				auto const side = left ? -1.0 : 1.0;
				auto const local = reference[bone].InverseTransformPosition(position);
				auto const u = side * local.X;
				auto const start = left ? 12.0 : 13.0;
				auto const radius = left ? 3.1 : 3.9;
				auto const neutral = 2.6 - radius;
				auto const angle = FMath::Clamp((local.Z - start) / radius, 0.0, 2.7);
				auto finger = local;
				if (angle > 0)
				{
					auto const ringRadius = radius - (u - neutral);
					finger.X = side * (2.6 - ringRadius * FMath::Cos(angle));
					finger.Z = start + ringRadius * FMath::Sin(angle);
				}
				auto const thumbWeight = smooth(left ? .8 : .1, left ? 2.0 : 1.3, u) * smooth(6.0, 9.0, local.Z);
				auto const thumbRotation = FQuat(FVector::YAxisVector, FMath::DegreesToRadians(-side * 40.0));
				auto const pivot = FVector(side * 2.5, 0, 8);
				auto const thumb = pivot + thumbRotation.RotateVector(local - pivot);
				auto const result = FMath::Lerp(finger, thumb, thumbWeight);
				delta += reference[bone].TransformVectorNoScale(result - local) * weight;
			}
			morphPositions[vertex] = FVector3f(delta);
			changed += !delta.IsNearlyZero(.001) ? 1 : 0;
		}
		target->CommitMeshDescription(lodIndex);
		UE_LOG(LogTemp, Display, TEXT("쥐는 손 모프 원본 LOD%d 정점=%d"), lodIndex, changed);
	}
	// 원본 정점이 아닌 별도 모프 속성을 저장해야 재빌드와 쿠킹에서도 유지된다.
	target->Build();
	target->MarkPackageDirty();
	morph = target->FindMorphTarget(WeaponGripCalibration::MorphName);
	return IsValid(morph) && morph->HasValidData();
}

bool UWeaponGripEditorLibrary::InspectHands(TSoftObjectPtr<USkeletalMesh> mesh, FString const& path)
{
	TObjectPtr<USkeletalMesh> const target = mesh.LoadSynchronous();
	if (!IsValid(target) || !target->GetImportedModel() || target->GetImportedModel()->LODModels.IsEmpty())
	{
		return false;
	}
	auto const& skeleton = target->GetRefSkeleton();
	TArray<FTransform> reference;
	for (int32 index = 0; index < skeleton.GetNum(); ++index)
	{
		auto const parent = skeleton.GetParentIndex(index);
		reference.Add(parent == INDEX_NONE ? skeleton.GetRefBonePose()[index] : skeleton.GetRefBonePose()[index] * reference[parent]);
	}
	TArray<FString> rows;
	for (FName const name : {FName(TEXT("LeftHand")), FName(TEXT("RightHand"))})
	{
		auto const bone = skeleton.FindBoneIndex(name);
		if (bone == INDEX_NONE)
		{
			return false;
		}
		for (auto const& section : target->GetImportedModel()->LODModels[0].Sections)
		{
			for (int32 index = 0; index < section.SoftVertices.Num(); ++index)
			{
				auto const& vertex = section.SoftVertices[index];
				float weight = 0;
				for (int32 influence = 0; influence < MAX_TOTAL_INFLUENCES; ++influence)
				{
					if (section.BoneMap[vertex.InfluenceBones[influence]] == bone)
					{
						weight += vertex.InfluenceWeights[influence] / 65535.0F;
					}
				}
				if (weight > .1F)
				{
					auto const local = reference[bone].InverseTransformPosition(FVector(vertex.Position));
					auto const normal = reference[bone].InverseTransformVectorNoScale(FVector(vertex.TangentZ));
					rows.Add(FString::Printf(TEXT("{\"hand\":\"%s\",\"index\":%d,\"weight\":%g,\"p\":[%g,%g,%g],\"n\":[%g,%g,%g]}"), *name.ToString(), section.BaseVertexIndex + index, weight, local.X, local.Y, local.Z, normal.X, normal.Y, normal.Z));
				}
			}
		}
	}
	return FFileHelper::SaveStringToFile(TEXT("[") + FString::Join(rows, TEXT(",")) + TEXT("]"), *path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
