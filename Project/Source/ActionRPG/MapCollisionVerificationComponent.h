#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MapCollisionVerificationComponent.generated.h"

class ATestLevelCharacter;

// 별도 검증 실행에서 실제 PC의 마을 이동과 패키지 충돌 설정을 확인한다.
UCLASS()
class ACTIONRPG_API UMapCollisionVerificationComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UMapCollisionVerificationComponent();
    virtual void TickComponent(float const deltaSeconds, ELevelTick const tickType, FActorComponentTickFunction* const tickFunction) override;
private:
    void Record(bool const success, FString const& label);
    void VerifySettings();
    void Finish();
    UPROPERTY() TObjectPtr<ATestLevelCharacter> _character;
    float _elapsed = 0;
    float _phaseElapsed = 0;
    int32 _route = -1;
    int32 _waypoint = 1;
    TArray<TArray<FVector>> _paths;
    TArray<FString> _routeNames;
    bool _passed = true;
    TArray<TSharedPtr<FJsonValue>> _checks;
};
