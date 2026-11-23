#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IdleVariationVerificationComponent.generated.h"
class ATestLevelCharacter;
class UIdleVariationComponent;
class UAnimMontage;

UCLASS()
class ACTIONRPG_API UIdleVariationVerificationComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	void Initialize(ATestLevelCharacter& character);
private:
	void Update();
	void Record(bool const result, FString const& name);
	void StartMovement();
	void StopMovement();
	void Finish();
	TWeakObjectPtr<ATestLevelCharacter> _character;
	UPROPERTY(Transient) TObjectPtr<UIdleVariationComponent> _idle;
	UPROPERTY(Transient) TArray<TObjectPtr<UAnimMontage>> _montages;
	FVector _origin;
	FVector _leftFoot;
	FVector _rightFoot;
	float _maximumFootDrift = 0;
	FTimerHandle _timer;
	float _start = 0;
	int32 _phase = 0;
	int32 _index = 0;
	int32 _checks = 0;
	bool _passed = true;
};
