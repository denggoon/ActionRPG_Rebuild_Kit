#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "WorldMapEditorLibrary.generated.h"
UCLASS()
class ACTIONRPGEDITOR_API UWorldMapEditorLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable,Category="지도") static bool BakeCurrentLevelMap();
};
