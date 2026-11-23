#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "WeaponGripEditorLibrary.generated.h"
class USkeletalMesh;
class UAnimBlueprint;
UCLASS()
class ACTIONRPGEDITOR_API UWeaponGripEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category="무기 제작")
	static bool InspectHands(TSoftObjectPtr<USkeletalMesh> mesh, FString const& path);
	UFUNCTION(BlueprintCallable, Category="무기 제작")
	static bool BuildGripMorph(TSoftObjectPtr<USkeletalMesh> mesh);
	UFUNCTION(BlueprintCallable, Category="무기 제작")
	static bool ConnectGrip(TSoftObjectPtr<UAnimBlueprint> blueprint);
};
