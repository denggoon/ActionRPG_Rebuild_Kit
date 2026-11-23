#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TargetingVerificationComponent.generated.h"
class ATestLevelCharacter;
class ATrainingDummyActor;
class UCharacterTargetingComponent;
class UCharacterDodgeComponent;
class UCharacterCombatComponent;
class UCombatHealthComponent;

// 명시적인 Development 검사 옵션에서만 임시 표적과 입력을 사용한다.
UCLASS()
class ACTIONRPG_API UTargetingVerificationComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	void Initialize(ATestLevelCharacter& character);
private:
	void Update();
	void BeginScenario();
	void FinishScenario();
	void UpdateCombination(float const time);
	int32 _combinationStarts = 0;
	bool _combinationReleased = false;
	bool _combinationSecondPressed = false;
	bool _combinationDirectionValid = true;
	bool _combinationMovementSeen = false;
	bool _combinationAttackStarted = false;
	bool _focusFirstPressed = false;
	bool _focusApproached = false;
	bool _focusTargetPressed = false;
	TWeakObjectPtr<AActor> _combinationFloor;
	TWeakObjectPtr<ATestLevelCharacter> _character;
	UPROPERTY(Transient) TObjectPtr<ATrainingDummyActor> _target;
	UPROPERTY(Transient) TObjectPtr<ATrainingDummyActor> _second;
	UPROPERTY(Transient) TObjectPtr<UCharacterTargetingComponent> _targeting;
	UPROPERTY(Transient) TObjectPtr<UCharacterDodgeComponent> _dodge;
	UPROPERTY(Transient) TObjectPtr<UCharacterCombatComponent> _combat;
	UPROPERTY(Transient) TObjectPtr<UCombatHealthComponent> _health;
	UPROPERTY(Transient) TObjectPtr<AActor> _wall;
	FVector _origin;
	FVector _stepOrigin;
	FVector2D _input;
	FTimerHandle _timer;
	float _start = 0;
	float _distance = 0;
	float _facingDot = 1;
	float _localSpeed = 0;
	float _savedCameraCollision = 0;
	int32 _scenario = -1;
	bool _pressed = false;
	bool _observed = false;
	bool _stepSeen = false;
	bool _immuneSeen = false;
	bool _recoverySeen = false;
	bool _reverseSeen = false;
	bool _passed = true;
	TArray<FString> _reports;
};
