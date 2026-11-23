#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "WeatherEditorLibrary.generated.h"
UCLASS()
class ACTIONRPGEDITOR_API UWeatherEditorLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="환경") static bool SetWaterActionNotify(FString const& path,float const time);
    UFUNCTION(BlueprintCallable, Category="환경") static bool SetWaterFootNotifies(FString const& path,TArray<float> const& left,TArray<float> const& right);
    UFUNCTION(BlueprintCallable, Category="환경") static bool BuildWaterContactProfile();
    UFUNCTION(BlueprintCallable, Category="환경") static bool BuildWaterSurfaceData(FString const& path);
    UFUNCTION(BlueprintCallable, Category="환경") static FString InspectWeatherSystem(FString const& path);
    UFUNCTION(BlueprintCallable, Category="환경") static bool BuildWeatherSystem(FString const& path, bool const snow);
};
