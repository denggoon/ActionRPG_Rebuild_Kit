#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GuardVerificationComponent.generated.h"
class ATestLevelCharacter;
class AStaticMeshActor;
class ACameraActor;
class UCharacterGuardComponent;
class UCharacterCombatComponent;
class UCombatHealthComponent;
UCLASS()
class ACTIONRPG_API UGuardVerificationComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	void Initialize(ATestLevelCharacter& character);
private:
	void Update();
	void Check(FString const& name, bool const passed);
	void Capture(FString const& name);
	void Key(FName const name, bool const down);
	bool UpdateDirectionCases();
	void Finish();
	void CheckGrip(FString const& name);
	TWeakObjectPtr<ATestLevelCharacter> _character;
	UPROPERTY(Transient) TObjectPtr<UCharacterGuardComponent> _guard;
	UPROPERTY(Transient) TObjectPtr<UCharacterCombatComponent> _combat;
	UPROPERTY(Transient) TObjectPtr<UCombatHealthComponent> _health;
	UPROPERTY(Transient) TObjectPtr<AStaticMeshActor> _hitTarget;
	UPROPERTY(Transient) TObjectPtr<UCombatHealthComponent> _targetHealth;
	UPROPERTY(Transient) TObjectPtr<ACameraActor> _camera;
	FTimerHandle _timer;
	FVector _moveOrigin;
	FVector _expectedMove;
	float _directionStart = 0;
	float _comboStart = 0;
	float _secondStart = -1;
	float _singleDuration = 0;
	float _comboDuration = 0;
	float _tapStart = 0;
	float _extensionSeconds = 0;
	float _extensionLastTime = 0;
	float _extensionLastProgress = 0;
	float _secondStageStart = -1;
	float _secondLaunchTime = -1;
	uint64 _motionCaptureFrame = MAX_uint64;
	int32 _motionFrame = 0;
	TArray<FString> _motionReports;
	int32 _directionCase = 0;
	int32 _directionState = 0;
	int32 _tapState = 0;
	FVector _origin;
	float _start = 0;
	float _yaw = 0;
	int32 _phase = -1;
	int32 _maxStage = 0;
	bool _pressed = false;
	bool _captured = false;
	bool _passed = true;
	TArray<FString> _checks;
	TArray<FString> _gripReports;
};
