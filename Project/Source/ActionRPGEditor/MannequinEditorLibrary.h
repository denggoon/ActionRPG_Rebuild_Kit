#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MannequinEditorLibrary.generated.h"

class UMaterialInterface;
class USkeletalMesh;
class USkeletalMeshSocket;
class USkeleton;
class UPhysicsAsset;
struct FReferenceSkeleton;

UCLASS()
class ACTIONRPGEDITOR_API UMannequinEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "목업")
	static bool BuildMannequin(TSoftObjectPtr<USkeletalMesh> source, FString const& path,
		TSoftObjectPtr<UMaterialInterface> material, FLinearColor const color, bool const robe);

	UFUNCTION(BlueprintCallable, Category = "목업")
	static bool ExportMannequinRig(TSoftObjectPtr<USkeletalMesh> source, FString const& file);

	UFUNCTION(BlueprintCallable, Category = "목업")
	static bool BuildMannequinFromRig(FString const& file, FString const& path, TSoftObjectPtr<UMaterialInterface> material, bool const robe);

private:
	static bool BuildFromRig(FReferenceSkeleton const& skeleton, USkeleton& animationSkeleton,
		TObjectPtr<UPhysicsAsset> physics, FBoxSphereBounds const& bounds,
		TArray<TObjectPtr<USkeletalMeshSocket>> const& sockets, FString const& path,
		UMaterialInterface& surface, FLinearColor const color, bool const robe);
};
