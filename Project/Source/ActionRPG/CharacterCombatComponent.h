#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CharacterCombatComponent.generated.h"

class ACharacter;
class UCharacterAttackSet;
class UWeaponPresentationComponent;
class UAnimMontage;
struct FRootMotionSource_ConstantForce;

UENUM(BlueprintType)
enum class EAirAttackPhase : uint8
{
	None,
	Raising,
	Striking,
	Descending,
	LandingRecovery
};

// 공격 입력 예약, 콤보, 이동에 의한 공격 취소를 처리한다.
UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class ACTIONRPG_API UCharacterCombatComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UCharacterCombatComponent();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "공격") TObjectPtr<UCharacterAttackSet> _attackSet;
	UFUNCTION(BlueprintCallable, Category = "공격") bool RequestAttack();
	UFUNCTION(BlueprintCallable, Category = "공격") void CancelAttack();
	UFUNCTION(BlueprintPure, Category = "공격") bool IsAttacking() const { return _stage >= 0 || _airPhase != EAirAttackPhase::None; }
	UFUNCTION(BlueprintPure, Category = "공격") EAirAttackPhase GetAirAttackPhase() const { return _airPhase; }
	UFUNCTION(BlueprintPure, Category = "공격") int32 GetAttackStage() const { return _stage + 1; }
	UFUNCTION(BlueprintPure, Category = "공격") float GetAttackProgress() const { return _progress; }
	UFUNCTION(BlueprintPure, Category = "공격") float GetWeaponVisibility() const;
	int32 GetAttackSerial() const { return _attackSerial; }
	int32 GetComboCycle() const { return _comboCycle; }
	bool IsAttackHeld() const { return _attackHeld; }
	bool HasAirLanded() const { return _airHasLanded; }
	TObjectPtr<UWeaponPresentationComponent> GetPresentation() const { return _presentation; }
	void NotifyMovementInput(bool const moving);
	void SetAttackHeld(bool const held) { _attackHeld = held; }
	void UpdateCombat();
	void SetAttackPoseEvaluation(bool const active);
protected:
	virtual void BeginPlay() override;
private:
	bool StartStage(int32 const index);
	bool StartAirAttack();
	void UpdateAirAttack();
	bool PlayAirMontage(UAnimMontage& montage);
	EAirAttackPhase _airPhase = EAirAttackPhase::None;
	float _airLandingTime = 0.0F;
	float _airOriginalGravityScale = 1.0F;
	float _airGravityScale = 1.0F;
	bool _airGravityModified = false;
	bool _airHasLanded = false;
	bool _attackHeld = false;
	UPROPERTY(Transient) TObjectPtr<UWeaponPresentationComponent> _presentation;
	UPROPERTY(Transient) TObjectPtr<UAnimMontage> _montage;
	TSharedPtr<FRootMotionSource_ConstantForce> _advanceSource;
	uint16 _advanceSourceId = 0;
	TWeakObjectPtr<ACharacter> _character;
	int32 _stage = -1;
	float _progress = 0.0F;
	float _advanceAnimationTime = 0.0F;
	float _lastInputTime = -1000.0F;
	bool _queuedNext = false;
	bool _weaponShown = false;
	int32 _attackSerial = 0;
	int32 _comboCycle = 0;
	uint8 _originalPoseTickOption = 0;
	bool _originalUpdateRateOptimization = false;
	bool _attackPoseEvaluation = false;
};
