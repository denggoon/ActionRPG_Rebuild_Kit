#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TreeSilhouetteEditorLibrary.generated.h"

class UTreeSilhouetteProfile;
UCLASS()
class ACTIONRPGEDITOR_API UTreeSilhouetteEditorLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category="MMO|Camera")
	static int32 MergeTreeProfile(TSoftObjectPtr<UTreeSilhouetteProfile> source);
    UFUNCTION(BlueprintCallable,Category="카메라") static bool BakeTreeProfile();
};
