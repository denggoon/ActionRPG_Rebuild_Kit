#include "MannequinEditorLibrary.h"

#include "Animation/Skeleton.h"
#include "Dom/JsonObject.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "ReferenceSkeleton.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	using FJsonValues = TArray<TSharedPtr<FJsonValue>>;

	FJsonValues Numbers(std::initializer_list<double> const values)
	{
		FJsonValues result;
		for (auto const value : values)
		{
			result.Add(MakeShared<FJsonValueNumber>(value));
		}
		return result;
	}

	void WriteVector(FJsonObject& object, FString const& key, FVector const& vector)
	{
		object.SetArrayField(key, Numbers({vector.X, vector.Y, vector.Z}));
	}

	FVector ReadVector(FJsonObject const& object, FString const& key)
	{
		auto const& values = object.GetArrayField(key);
		if (values.Num() != 3)
		{
			return FVector::ZeroVector;
		}
		return {values[0]->AsNumber(), values[1]->AsNumber(), values[2]->AsNumber()};
	}
}

bool UMannequinEditorLibrary::ExportMannequinRig(TSoftObjectPtr<USkeletalMesh> const source, FString const& file)
{
	TObjectPtr<USkeletalMesh> const mesh = source.LoadSynchronous();
	if (!IsValid(mesh) || !IsValid(mesh->GetSkeleton()))
	{
		return false;
	}
	auto const document = MakeShared<FJsonObject>();
	document->SetNumberField(TEXT("version"), 1);
	document->SetStringField(TEXT("skeleton"), FSoftObjectPath(mesh->GetSkeleton()).ToString());
	document->SetStringField(TEXT("physics"), FSoftObjectPath(mesh->GetPhysicsAsset()).ToString());
	auto const bounds = mesh->GetImportedBounds();
	WriteVector(*document, TEXT("origin"), bounds.Origin);
	WriteVector(*document, TEXT("extent"), bounds.BoxExtent);
	document->SetNumberField(TEXT("radius"), bounds.SphereRadius);
	auto const& skeleton = mesh->GetRefSkeleton();
	auto const& pose = skeleton.GetRawRefBonePose();
	auto const& bones = skeleton.GetRawRefBoneInfo();
	FJsonValues boneRows;
	for (int32 index = 0; index < bones.Num(); ++index)
	{
		auto const row = MakeShared<FJsonObject>();
		auto const& bone = bones[index];
		auto const& frame = pose[index];
		auto const rotation = frame.GetRotation();
		row->SetStringField(TEXT("name"), bone.ExportName);
		row->SetNumberField(TEXT("parent"), bone.ParentIndex);
		WriteVector(*row, TEXT("position"), frame.GetTranslation());
		WriteVector(*row, TEXT("scale"), frame.GetScale3D());
		row->SetArrayField(TEXT("rotation"), Numbers({rotation.X, rotation.Y, rotation.Z, rotation.W}));
		boneRows.Add(MakeShared<FJsonValueObject>(row));
	}
	document->SetArrayField(TEXT("bones"), MoveTemp(boneRows));
	FJsonValues socketRows;
	for (auto const& socket : mesh->GetMeshOnlySocketList())
	{
		if (!IsValid(socket))
		{
			continue;
		}
		auto const row = MakeShared<FJsonObject>();
		row->SetStringField(TEXT("name"), socket->SocketName.ToString());
		row->SetStringField(TEXT("bone"), socket->BoneName.ToString());
		WriteVector(*row, TEXT("position"), socket->RelativeLocation);
		WriteVector(*row, TEXT("scale"), socket->RelativeScale);
		auto const rotation = socket->RelativeRotation;
		WriteVector(*row, TEXT("rotation"), FVector(rotation.Pitch, rotation.Yaw, rotation.Roll));
		row->SetBoolField(TEXT("always_animated"), socket->bForceAlwaysAnimated);
		socketRows.Add(MakeShared<FJsonValueObject>(row));
	}
	document->SetArrayField(TEXT("sockets"), MoveTemp(socketRows));
	FString json;
	return FJsonSerializer::Serialize(document, TJsonWriterFactory<>::Create(&json)) &&
		FFileHelper::SaveStringToFile(json, *file, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

bool UMannequinEditorLibrary::BuildMannequinFromRig(FString const& file, FString const& path,
	TSoftObjectPtr<UMaterialInterface> const material, bool const robe)
{
	FString json;
	TSharedPtr<FJsonObject> document;
	if (!FFileHelper::LoadFileToString(json, *file) ||
		!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json), document) ||
		!document.IsValid() || document->GetIntegerField(TEXT("version")) != 1)
	{
		return false;
	}
	TSoftObjectPtr<USkeleton> const skeletonAsset(FSoftObjectPath(document->GetStringField(TEXT("skeleton"))));
	TSoftObjectPtr<UPhysicsAsset> const physicsAsset(FSoftObjectPath(document->GetStringField(TEXT("physics"))));
	TObjectPtr<USkeleton> const animationSkeleton = skeletonAsset.LoadSynchronous();
	TObjectPtr<UPhysicsAsset> const physics = physicsAsset.LoadSynchronous();
	TObjectPtr<UMaterialInterface> const surface = material.LoadSynchronous();
	if (!IsValid(animationSkeleton) || !IsValid(surface) || (!physicsAsset.IsNull() && !IsValid(physics)))
	{
		return false;
	}
	FReferenceSkeleton skeleton;
	{
		FReferenceSkeletonModifier modifier(skeleton, animationSkeleton);
		for (auto const& entry : document->GetArrayField(TEXT("bones")))
		{
			auto const row = entry->AsObject();
			auto const label = row->GetStringField(TEXT("name"));
			auto const name = FName(*label);
			auto const parent = row->GetIntegerField(TEXT("parent"));
			auto const count = skeleton.GetRawBoneNum();
			auto const& values = row->GetArrayField(TEXT("rotation"));
			if (name.IsNone() || skeleton.FindRawBoneIndex(name) != INDEX_NONE || values.Num() != 4 ||
				(count == 0 ? parent != INDEX_NONE : parent < 0 || parent >= count))
			{
				return false;
			}
			auto const rotation = FQuat(values[0]->AsNumber(), values[1]->AsNumber(), values[2]->AsNumber(), values[3]->AsNumber());
			modifier.Add(FMeshBoneInfo(name, label, parent),
				FTransform(rotation, ReadVector(*row, TEXT("position")), ReadVector(*row, TEXT("scale"))));
		}
	}
	TArray<TObjectPtr<USkeletalMeshSocket>> sockets;
	for (auto const& entry : document->GetArrayField(TEXT("sockets")))
	{
		auto const row = entry->AsObject();
		auto const bone = FName(*row->GetStringField(TEXT("bone")));
		if (skeleton.FindBoneIndex(bone) == INDEX_NONE)
		{
			return false;
		}
		TObjectPtr<USkeletalMeshSocket> const socket = NewObject<USkeletalMeshSocket>();
		socket->SocketName = FName(*row->GetStringField(TEXT("name")));
		socket->BoneName = bone;
		socket->RelativeLocation = ReadVector(*row, TEXT("position"));
		socket->RelativeScale = ReadVector(*row, TEXT("scale"));
		auto const rotation = ReadVector(*row, TEXT("rotation"));
		socket->RelativeRotation = FRotator(rotation.X, rotation.Y, rotation.Z);
		socket->bForceAlwaysAnimated = row->GetBoolField(TEXT("always_animated"));
		sockets.Add(socket);
	}
	auto const bounds = FBoxSphereBounds(ReadVector(*document, TEXT("origin")), ReadVector(*document, TEXT("extent")),
		document->GetNumberField(TEXT("radius")));
	return BuildFromRig(skeleton, *animationSkeleton, physics, bounds, sockets, path, *surface, FLinearColor::White, robe);
}
