#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "QuestVerificationComponent.generated.h"
class ATestLevelCharacter;
class ATrainingDummyActor;
class UQuestProgressComponent;
class UCombatHitDetectionComponent;
class UCharacterTargetingComponent;
class UIdleVariationComponent;

UCLASS()
class ACTIONRPG_API UQuestVerificationComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	void Initialize(ATestLevelCharacter& character);
private:
	void Update();
	void CheckRules();
	void Record(bool const result, FString const& name);
	void Finish();
	TWeakObjectPtr<ATestLevelCharacter> _character;
	UPROPERTY(Transient) TObjectPtr<ATrainingDummyActor> _target;
	UPROPERTY(Transient) TObjectPtr<ATrainingDummyActor> _second;
	UPROPERTY(Transient) TObjectPtr<UQuestProgressComponent> _quest;
	UPROPERTY(Transient) TObjectPtr<UCombatHitDetectionComponent> _hits;
	UPROPERTY(Transient) TObjectPtr<UCharacterTargetingComponent> _targeting;
	UPROPERTY(Transient) TObjectPtr<UIdleVariationComponent> _idle;
	FVector _origin;
	FTimerHandle _timer;
	float _start = 0;
	int32 _phase = -1;
	int32 _checks = 0;
	int32 _firstIdle = INDEX_NONE;
	bool _passed = true;
	bool _pressed = false;
};
