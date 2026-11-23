#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "WadingSettingsBinding.generated.h"
class UWadingMovementComponent;

UCLASS()
class ACTIONRPG_API UWadingSettingsBinding : public UObject
{
    GENERATED_BODY()
public:
    UPROPERTY() TObjectPtr<UWadingMovementComponent> _movement;
    UFUNCTION() void EnabledChanged(bool const enabled);
    UFUNCTION() void WaistChanged(float const value);
    UFUNCTION() void TransitionChanged(float const value);
};
