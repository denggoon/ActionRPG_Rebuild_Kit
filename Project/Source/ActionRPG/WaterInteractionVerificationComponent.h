#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WaterInteractionVerificationComponent.generated.h"
class ATestLevelCharacter;
class ATimeOfDayController;
class UWaterInteractionComponent;
UCLASS()
class ACTIONRPG_API UWaterInteractionVerificationComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UWaterInteractionVerificationComponent();
    virtual void TickComponent(float const deltaSeconds,ELevelTick const tickType,FActorComponentTickFunction* const tickFunction) override;
private:
    void Record(bool const passed,FString const& label);
    void Capture(FString const& name);
    void Place();
    UPROPERTY() TObjectPtr<ATestLevelCharacter> _character;
    UPROPERTY() TObjectPtr<ATimeOfDayController> _controller;
    UPROPERTY() TObjectPtr<UWaterInteractionComponent> _water;
    UPROPERTY() TObjectPtr<AActor> _bridge;
    FVector _ground = FVector::ZeroVector;
    FVector _original = FVector::ZeroVector;
    FVector _direction = FVector::ForwardVector;
    TArray<TSharedPtr<FJsonValue>> _checks;
    float _elapsed = 0;
    int32 _step = 0;
    int32 _before = 0;
    int32 _beforeLanding = 0;
    int32 _observedNotifies = 0;
    bool _passed = true;
};
