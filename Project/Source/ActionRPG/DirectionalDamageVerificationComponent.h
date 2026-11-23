#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatHitTypes.h"
#include "DirectionalDamageVerificationComponent.generated.h"
class ATestLevelCharacter;
class ATrainingDummyActor;
class UCombatHealthComponent;
class UCharacterCombatComponent;
class UCombatDamageRules;

// -VerifyDirectionalDamage 옵션으로 경계값과 실제 검 타격을 검사한다.
UCLASS()
class ACTIONRPG_API UDirectionalDamageVerificationComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	void Initialize(ATestLevelCharacter& character);
private:
	void CheckRules();
	void Update();
	void BeginScenario();
	void FinishScenario();
	TWeakObjectPtr<ATestLevelCharacter> _character;
	UPROPERTY(Transient) TObjectPtr<ATrainingDummyActor> _target;
	UPROPERTY(Transient) TObjectPtr<UCombatHealthComponent> _health;
	UPROPERTY(Transient) TObjectPtr<UCharacterCombatComponent> _combat;
	UPROPERTY(Transient) TObjectPtr<UCombatDamageRules> _rules;
	FVector _origin = FVector::ZeroVector;
	FTimerHandle _timer;
	float _start = 0;
	int32 _scenario = -1;
	int32 _ruleChecks = 0;
	bool _pressed = false;
	bool _airRequested = false;
	bool _passed = true;
	TArray<FString> _reports;
};
