#include "MannequinEditorLibrary.h"
#include "Animation/AnimationAsset.h"
#include "Animation/Skeleton.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "BoneWeights.h"
#include "Dom/JsonObject.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Rendering/SkeletalMeshLODModel.h"
#include "Rendering/SkeletalMeshModel.h"
#include "SkeletalMeshAttributes.h"
#include "SkeletalMeshTypes.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/Package.h"

bool UMannequinEditorLibrary::BuildMannequin(TSoftObjectPtr<USkeletalMesh> const source, FString const& path,
	TSoftObjectPtr<UMaterialInterface> const material, FLinearColor const color, bool const robe)
{
	TObjectPtr<USkeletalMesh> const original = source.LoadSynchronous();
	TObjectPtr<UMaterialInterface> const surface = material.LoadSynchronous();
	if (!IsValid(original) || !IsValid(surface) || !IsValid(original->GetSkeleton()))
	{
		return false;
	}
	return BuildFromRig(original->GetRefSkeleton(), *original->GetSkeleton(), original->GetPhysicsAsset(),
		original->GetImportedBounds(), original->GetMeshOnlySocketList(), path, *surface, color, robe);
}

bool UMannequinEditorLibrary::BuildFromRig(FReferenceSkeleton const& skeleton, USkeleton& animationSkeleton,
	TObjectPtr<UPhysicsAsset> const physics, FBoxSphereBounds const& bounds,
	TArray<TObjectPtr<USkeletalMeshSocket>> const& sockets, FString const& path,
	UMaterialInterface& surface, FLinearColor const color, bool const robe)
{
	auto const& pose = skeleton.GetRawRefBonePose();
	TArray<FTransform> frames;
	FMeshDescription description;
	FSkeletalMeshAttributes attributes(description);
	attributes.Register();
	auto const positions = attributes.GetVertexPositions();
	auto colors = attributes.GetVertexInstanceColors();
	auto weights = attributes.GetVertexSkinWeights();
	auto const group = description.CreatePolygonGroup();
	FName const slot(TEXT("Mannequin"));
	attributes.GetPolygonGroupMaterialSlotNames()[group] = slot;
	for (int32 index = 0; index < pose.Num(); ++index)
	{
		auto const parent = skeleton.GetParentIndex(index);
		frames.Add(parent == INDEX_NONE ? pose[index] : pose[index] * frames[parent]);
		auto const bone = attributes.CreateBone();
		attributes.GetBoneNames()[bone] = skeleton.GetBoneName(index);
		attributes.GetBoneParentIndices()[bone] = parent;
		attributes.GetBonePoses()[bone] = pose[index];
	}
	auto normals = attributes.GetVertexInstanceNormals();
	auto tangents = attributes.GetVertexInstanceTangents();
	auto signs = attributes.GetVertexInstanceBinormalSigns();
	auto uvs = attributes.GetVertexInstanceUVs();
	uvs.SetNumChannels(1);
	auto const extent = bounds.BoxExtent;
	auto const unit = extent.Z * .1;


	auto const name = [&](int32 const index)
	{
		auto result = skeleton.GetBoneName(index).ToString().ToLower();
		result.RemoveFromStart(TEXT("mixamorig"));
		result.RemoveFromStart(TEXT(":"));
		result.RemoveFromStart(TEXT("_"));
		return result;
	};
	auto const find = [&](FString const& key) -> int32
	{
		for (int32 index=0; index<pose.Num(); ++index)
		{
			if (name(index)==key)
			{
				return index;
			}
		}
		return INDEX_NONE;
	};
	auto const pelvis = find(TEXT("hips"));
	auto const head = find(TEXT("head"));
	if (pelvis==INDEX_NONE || head==INDEX_NONE || unit<1)
	{
		return false;
	}
	auto const pivot = [&](int32 const index) { return frames[index].GetLocation(); };
	auto forward = FVector::YAxisVector;
	auto const toe = find(TEXT("lefttoebase"));
	auto const ankle = find(TEXT("leftfoot"));
	if (toe!=INDEX_NONE && ankle!=INDEX_NONE)
	{
		auto const direction = pivot(toe)-pivot(ankle);
		forward = FVector(direction.X,direction.Y,0).GetSafeNormal(UE_SMALL_NUMBER,forward);
	}
	auto const up = FVector::UpVector;
	auto const right = FVector::CrossProduct(forward,up);
	struct FPoint
	{
		FVertexID _vertex;
		FVector _normal;
		FVector2f _uv = FVector2f::ZeroVector;
	};
	auto const vertex = [&](FVector const& position,FVector const& normal,int32 const first,int32 const second,double const blend)
	{
		auto const index = description.CreateVertex();
		positions[index] = FVector3f(position);
		UE::AnimationCore::FBoneWeight const influences[] = {
			UE::AnimationCore::FBoneWeight(static_cast<uint16>(first), static_cast<float>(first==second ? 1.0 : 1.0-blend)),
			UE::AnimationCore::FBoneWeight(static_cast<uint16>(second), static_cast<float>(blend))};
		weights.Set(index, MakeArrayView(influences,first==second ? 1 : 2));
		return FPoint{index,normal};
	};
	auto const triangle = [&](FPoint const& first,FPoint const& second,FPoint const& third,FLinearColor const shade)
	{
		FPoint const corners[] = {first,second,third};
		FVertexInstanceID instances[3];
		for (int32 corner=0; corner<3; ++corner)
		{
			auto const instance = description.CreateVertexInstance(corners[corner]._vertex);
			instances[corner] = instance;
			colors[instance] = FVector4f(shade.R,shade.G,shade.B,1);
			normals[instance] = FVector3f(corners[corner]._normal);
			auto const normal = corners[corner]._normal;
			tangents[instance] = FVector3f(FVector::CrossProduct(
				FMath::Abs(normal.Z) < .95 ? FVector::UpVector : FVector::XAxisVector, normal).GetSafeNormal());
			signs[instance] = 1;
			uvs.Set(instance, 0, corners[corner]._uv);
		}
		description.CreateTriangle(group,instances);
	};
	if (robe)
	{
#include "FemaleMannequinParts.inl"
	}
	else
	{
#include "AtlasMannequinParts.inl"
	}
	TObjectPtr<UPackage> const package = CreatePackage(*path);
	auto const existing = MakeWeakObjectPtr(FindObject<USkeletalMesh>(package, *FPackageName::GetShortName(path)));
	TObjectPtr<USkeletalMesh> const mesh = existing.IsValid() ? existing.Get()
		: NewObject<USkeletalMesh>(package, *FPackageName::GetShortName(path), RF_Public | RF_Standalone);
	mesh->SetSkeleton(&animationSkeleton);
	mesh->SetRefSkeleton(skeleton);
	mesh->SetPhysicsAsset(physics);
	if (!existing.IsValid())
	{
		for (auto const& socket : sockets)
		{
			mesh->GetMeshOnlySocketList().Add(DuplicateObject(socket.Get(), mesh.Get()));
		}
		mesh->GetMaterials().Add(FSkeletalMaterial(&surface, true, false, slot, slot));
		auto& lod = mesh->AddLODInfo();
		lod.BuildSettings.bRecomputeTangents = true;
		mesh->GetImportedModel()->LODModels.Add(new FSkeletalMeshLODModel());
	}
	if (auto const lod = mesh->GetLODInfo(0); lod)
	{
		lod->BuildSettings.bRecomputeNormals = false;
		lod->BuildSettings.bRecomputeTangents = false;
	}
	mesh->SetImportedBounds(bounds);
	mesh->SetHasVertexColors(true);
	mesh->SetVertexColorGuid(FGuid::NewGuid());
	mesh->CreateMeshDescription(0, MoveTemp(description));
	if (!mesh->CommitMeshDescription(0))
	{
		return false;
	}
	mesh->CalculateInvRefMatrices();
	mesh->Build();
	if (!existing.IsValid())
	{
		FAssetRegistryModule::AssetCreated(mesh);
	}
	mesh->MarkPackageDirty();
	return true;
}
