#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CharacterDodgeComponent.generated.h"

class ACharacter;
class UAnimMontage;
struct FRootMotionSource_ConstantForce;
DECLARE_MULTICAST_DELEGATE(FQuickStepStarted);

// 구르기 입력, 이동, 무적 시간을 관리한다.
UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class ACTIONRPG_API UCharacterDodgeComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UCharacterDodgeComponent();
	FQuickStepStarted _onQuickStepStarted;
	UPROPERTY(EditAnywhere, Category = "구르기") TObjectPtr<UAnimMontage> _standingMontage;
	UPROPERTY(EditAnywhere, Category = "구르기") TObjectPtr<UAnimMontage> _movingMontage;
	// 순서는 전진, 후진, 왼쪽, 오른쪽이다.
	UPROPERTY(EditAnywhere, Category = "퀵스텝") TArray<TObjectPtr<UAnimMontage>> _quickStepMontages;
	UPROPERTY(EditAnywhere, Category = "퀵스텝") float _quickStepDistance = 180.0F;
	UPROPERTY(EditAnywhere, Category = "퀵스텝") float _quickStepCooldown = 0.25F;
	UPROPERTY(EditAnywhere, Category = "퀵스텝") float _quickStepInvulnerableStart = 0.08F;
	UPROPERTY(EditAnywhere, Category = "퀵스텝") float _quickStepInvulnerableEnd = 0.65F;
	bool RequestQuickStep(FVector2D const input);
	bool IsQuickStepping() const { return IsDodging() && _quickStep; }
	bool IsInvulnerable() const;
	UPROPERTY(EditAnywhere, Category = "구르기", meta = (ClampMin = "0")) float _distance = 320.0F;
	// 구르기 이동은 초반에 끝내고, 이후에는 낙법과 기립 동작을 재생한다.
	UPROPERTY(EditAnywhere, Category = "구르기", meta = (ClampMin = "0.1", ClampMax = "1")) float _travelDurationFraction = 0.55F;
	UPROPERTY(EditAnywhere, Category = "구르기", meta = (ClampMin = "0.55", ClampMax = "1")) float _movementResumeFraction = 0.85F;
	UFUNCTION(BlueprintCallable, Category = "구르기") bool RequestDodge(FVector const direction, bool const moving);
	UFUNCTION(BlueprintPure, Category = "구르기") bool IsDodging() const;
	UFUNCTION(BlueprintPure, Category = "구르기") bool IsMovementLocked() const { return IsDodging() && !_movementReleased; }
	UFUNCTION(BlueprintPure, Category = "구르기") bool IsRunningRecovery() const { return IsDodging() && _movementReleased; }
	UFUNCTION(BlueprintPure, Category = "구르기") FVector GetDodgeDirection() const { return _direction; }
	void NotifyMovementInput(bool const moving);
	void UpdateDodge(float const deltaSeconds);
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type const reason) override;
private:
	bool BeginDodge(TObjectPtr<UAnimMontage> const montage, FVector const direction, bool const quickStep);
	void FinishDodge();
	TWeakObjectPtr<ACharacter> _character;
	UPROPERTY(Transient) TObjectPtr<UAnimMontage> _montage;
	TSharedPtr<FRootMotionSource_ConstantForce> _motion;
	FVector _direction = FVector::ForwardVector;
	float _elapsed = 0;
	float _duration = 0;
	uint16 _motionId = 0;
	uint8 _originalPoseTickOption = 0;
	bool _originalUpdateRateOptimization = false;
	bool _active = false;
	bool _movementReleased = false;
	bool _quickStep = false;
	float _nextQuickStepTime = 0;
};
