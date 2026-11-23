#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "CharacterLocomotionAnimInstance.generated.h"

// 이동 물리를 읽고 ABP의 상태 전환에 필요한 값만 전달한다.
UCLASS(Blueprintable)
class ACTIONRPG_API UCharacterLocomotionAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
    UFUNCTION() void AnimNotify_WaterAction();
    UFUNCTION() void AnimNotify_WaterFootLeft();
    UFUNCTION() void AnimNotify_WaterFootRight();
	virtual void NativeUpdateAnimation(float const deltaSeconds) override;

	UFUNCTION(BlueprintPure, Category = "검증")
	FName GetLocomotionState() const;

	UPROPERTY(BlueprintReadOnly, Category = "이동")
	float _speed = 0.0F;
	UPROPERTY(BlueprintReadOnly, Category = "이동")
	float _strideSpeed = 0.0F;
	UPROPERTY(BlueprintReadOnly, Category = "주목") bool _targeting = false;
	UPROPERTY(BlueprintReadOnly, Category = "주목") float _forwardSpeed = 0;
	UPROPERTY(BlueprintReadOnly, Category = "주목") float _rightSpeed = 0;

	UPROPERTY(BlueprintReadOnly, Category = "이동")
	float _movementPlayRate = 1.0F;

	UPROPERTY(BlueprintReadOnly, Category = "이동")
	float _verticalSpeed = 0.0F;

	UPROPERTY(BlueprintReadOnly, Category = "점프")
	bool _inAir = false;

	UPROPERTY(BlueprintReadOnly, Category = "점프")
	bool _grounded = true;

	UPROPERTY(BlueprintReadOnly, Category = "점프")
	bool _resumeGroundMovement = false;

	UPROPERTY(BlueprintReadOnly, Category = "점프")
	bool _jumpTriggered = false;

	UPROPERTY(BlueprintReadOnly, Category = "보조 움직임")
	FVector _secondaryWindForce = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "보조 움직임")
	float _secondaryMotionAlpha = 1.0F;

UPROPERTY(BlueprintReadOnly, Category="가드") bool _guarding = false;
	UPROPERTY(BlueprintReadOnly, Category="가드") float _guardGripAlpha = 0;
	UPROPERTY(BlueprintReadOnly, Category="가드") bool _guardHolding = false;
	UPROPERTY(BlueprintReadOnly, Category="가드") bool _guardMirror = false;
	UPROPERTY(BlueprintReadOnly, Category="가드") float _guardTime = 0;
	UPROPERTY(BlueprintReadOnly, Category="가드") float _guardForward = 0;
	UPROPERTY(BlueprintReadOnly, Category="가드") float _guardRight = 0;
	UPROPERTY(BlueprintReadOnly, Category="가드") float _guardPlayRate = 1;
private:
    void QueueWaterFoot(int32 const side);
    TWeakObjectPtr<class UWaterInteractionComponent> _waterContact;
	int32 _previousJumpCount = 0;
	bool _previousInAir = false;
	FVector _previousSecondaryLocation = FVector::ZeroVector;
	bool _secondaryLocationInitialized = false;
	float _secondaryIdleTime = 0.0F;
	float _secondaryRecoveryTime = -1.0F;
	bool _secondaryNeedsRecovery = false;
	bool _secondaryRecoveryReset = false;
};
