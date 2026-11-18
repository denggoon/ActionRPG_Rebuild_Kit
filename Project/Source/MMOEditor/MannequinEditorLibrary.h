#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MannequinEditorLibrary.generated.h"

class UMaterialInterface;
class USkeletalMesh;

UCLASS()
class MMOEDITOR_API UMannequinEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "목업")
	static bool BuildMannequin(TSoftObjectPtr<USkeletalMesh> source, FString const& path,
		TSoftObjectPtr<UMaterialInterface> material, FLinearColor const color, bool const robe);
};
