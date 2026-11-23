#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DodgeVerificationComponent.generated.h"
class ATestLevelCharacter;
class UCharacterDodgeComponent;
class UCharacterCombatComponent;
class UCombatHealthComponent;

// -VerifyDodge 실행 옵션으로 구르기 입력, 무적, 충돌을 검사한다.
UCLASS()
class ACTIONRPG_API UDodgeVerificationComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	void Initialize(ATestLevelCharacter& character);
private:
	void Update();
	void BeginScenario();
	void FinishScenario();
	TWeakObjectPtr<ATestLevelCharacter> _character;
	UPROPERTY(Transient) TObjectPtr<UCharacterDodgeComponent> _dodge;
	UPROPERTY(Transient) TObjectPtr<UCharacterCombatComponent> _combat;
	UPROPERTY(Transient) TObjectPtr<UCombatHealthComponent> _health;
	UPROPERTY(Transient) TObjectPtr<AActor> _wall;
	FVector _origin = FVector::ZeroVector;
	FVector _rollStart = FVector::ZeroVector;
	FVector _rollEnd = FVector::ZeroVector;
	FVector _recoveryPosition = FVector::ZeroVector;
	bool _recoverySampled = false;
	bool _runningRecoverySeen = false;
	FVector _runningStart = FVector::ZeroVector;
	float _finishedRollDuration = 0;
	float _start = 0;
	float _rollTime = 0;
	FTimerHandle _timer;
	int32 _scenario = -1;
	int32 _rollCount = 0;
	bool _pressed = false;
	bool _wasRolling = false;
	bool _immune = true;
	bool _damageRestored = false;
	bool _attackCancelled = false;
	bool _passed = true;
	TArray<FString> _reports;
};
