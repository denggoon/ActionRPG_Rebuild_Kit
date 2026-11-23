#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WadingMovementComponent.generated.h"
class ACharacter;
class UWaterInteractionComponent;
class UWaterContactProfile;

// 수중 이동 규칙은 날씨와 시각 효과의 켜짐 상태에서 분리한다.
UCLASS()
class ACTIONRPG_API UWadingMovementComponent : public UActorComponent
{
    GENERATED_BODY()
public:
	void RefreshBodyReference();
    UWadingMovementComponent();
    virtual void BeginPlay() override;
    void UpdateResistance(float const deltaSeconds);
    float GetWaistHeight() const { return _waistHeight; }
    float GetSpeedScale() const { return _speedScale; }
    float GetDepthRatio() const { return _depthRatio; }
    bool IsSubmerged() const { return _submerged; }
    bool IsEnabled() const { return _enabled; }
    float GetWaistSpeed() const { return _waistSpeed; }
    float GetTransition() const { return _transition; }
    void SetTuning(bool const enabled, float const waistSpeed, float const transition, bool const persist = true);
private:
    UPROPERTY() TObjectPtr<ACharacter> _character;
    UPROPERTY() TObjectPtr<UWaterContactProfile> _profile;
    TWeakObjectPtr<UWaterInteractionComponent> _water;
    FVector _referenceWaist = FVector::ZeroVector;
    float _speedScale = 1;
    float _depthRatio = 0;
    float _waistHeight = 90;
    float _lookupTime = 0;
    float _waistSpeed = .55F;
    float _transition = .25F;
    bool _submerged = false;
    bool _enabled = true;
};
