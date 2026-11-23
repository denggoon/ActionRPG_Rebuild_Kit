#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TrainingVerificationComponent.generated.h"
class ATestLevelCharacter;
class ATrainingDummyActor;
class UCharacterCombatComponent;
class UCombatHealthComponent;

// -VerifyTraining 실행 옵션으로 훈련 타격을 검사한다.
UCLASS()
class ACTIONRPG_API UTrainingVerificationComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	void Initialize(ATestLevelCharacter& character);
private:
	void Update();
	void BeginScenario();
	void FinishScenario();
	void Finish();
	TWeakObjectPtr<ATestLevelCharacter> _character;
	UPROPERTY(Transient) TObjectPtr<UCharacterCombatComponent> _combat;
	UPROPERTY(Transient) TObjectPtr<ATrainingDummyActor> _target;
	UPROPERTY(Transient) TObjectPtr<ATrainingDummyActor> _secondTarget;
	UPROPERTY(Transient) TObjectPtr<AActor> _wall;
	UPROPERTY(Transient) TObjectPtr<UCombatHealthComponent> _health;
	FVector _origin = FVector::ZeroVector;
	FTimerHandle _timer;
	TArray<FString> _reports;
	TSet<int32> _hitStages;
	TMap<int32, int32> _hitsBySerial;
	float _start = 0.0F;
	int32 _scenario = -1;
	int32 _previousHits = 0;
	bool _pressed = false;
	bool _doubleJumped = false;
	bool _airRequested = false;
	bool _sawDefeat = false;
	bool _passed = true;
};
