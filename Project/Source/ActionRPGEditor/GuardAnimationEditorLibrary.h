#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GuardAnimationEditorLibrary.generated.h"
class UAnimBlueprint;
class UAnimSequence;

UCLASS()
class ACTIONRPGEDITOR_API UGuardAnimationEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category="애니메이션 제작|가드")
	static bool ConfigureGuard(TSoftObjectPtr<UAnimBlueprint> blueprint, FString const& folder,
		TArray<TSoftObjectPtr<UAnimSequence>> const& clips);
};
