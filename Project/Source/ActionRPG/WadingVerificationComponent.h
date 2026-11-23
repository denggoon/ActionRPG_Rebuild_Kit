#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WadingVerificationComponent.generated.h"
class ATestLevelCharacter;
class UWadingMovementComponent;
class UWaterInteractionComponent;
class ATimeOfDayController;
class UBoxComponent;
UCLASS()
class ACTIONRPG_API UWadingVerificationComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UWadingVerificationComponent();
    virtual void TickComponent(float const deltaSeconds,ELevelTick const tickType,FActorComponentTickFunction* const tickFunction) override;
private:
    void Record(bool const passed,FString const& label);
    void Place(float const ratio);
    void Capture(FString const& name);
    void Finish();
    UPROPERTY() TObjectPtr<ATestLevelCharacter> _character;
    UPROPERTY() TObjectPtr<UWadingMovementComponent> _movement;
    UPROPERTY() TObjectPtr<UWaterInteractionComponent> _water;
    UPROPERTY() TObjectPtr<ATimeOfDayController> _controller;
    UPROPERTY() TObjectPtr<AActor> _platform;
    UPROPERTY() TObjectPtr<UBoxComponent> _floor;
    FVector _travelDirection = FVector::ForwardVector;
    FVector _surface = FVector::ZeroVector;
    FVector _start = FVector::ZeroVector;
    float _elapsed = 0;
    float _actionCaptureDelay = -1;
    float _waterDistance = 0;
    float _dryDistance = 0;
    float _jumpVelocity = 0;
    int32 _stage = 0;
    int32 _before = 0;
    int32 _landing = 0;
    int32 _notifies = 0;
    bool _passed = true;
    bool _savedEnabled = true;
    float _savedWaist = .55F;
    float _savedTransition = .25F;
    TArray<TSharedPtr<FJsonValue>> _checks;
};
