#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatHitTypes.h"
#include "CharacterGuardComponent.generated.h"

class ACharacter;
class UCharacterGuardSettings;
class UAnimMontage;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FGuardBlockedEvent, float, preventedDamage, FVector, point);

UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class ACTIONRPG_API UCharacterGuardComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UCharacterGuardComponent();
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="가드") TObjectPtr<UCharacterGuardSettings> _settings;
	UPROPERTY(BlueprintAssignable, Category="가드") FGuardBlockedEvent _onBlocked;
	bool BeginGuard();
	void UpdateGuard(float const deltaSeconds, bool const held, bool const blocked);
	void CancelGuard();
	bool RequestKick();
	bool OwnsAttackInput() const { return _guarding || IsKicking() || _consumeAttack; }
	bool IsGuarding() const { return _guarding; }
	bool IsKicking() const { return _kick >= 0; }
	bool LocksFacing() const { return _guarding || IsKicking(); }
	bool IsHoldingPose() const;
	float GetEntryTime() const { return _elapsed; }
	float GetFacingYaw() const { return _facingYaw; }
	float GetMovementSpeed() const;
	int32 GetKickStage() const { return _kick + 1; }
	float GetKickProgress() const { return _kickProgress; }
	float ReduceDamage(FCombatHitRequest const& request, float const damage);
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type const reason) override;
private:
	bool StartKick(int32 const stage);
	void FinishKick();
	void UpdateFootHits();
	void SetWeapon(bool const visible);
	TWeakObjectPtr<ACharacter> _character;
	UPROPERTY(Transient) TObjectPtr<UAnimMontage> _montage;
	TSet<TWeakObjectPtr<AActor>> _hitTargets;
	FDelegateHandle _deactivateHandle;
	FVector _previousFoot = FVector::ZeroVector;
	float _facingYaw = 0;
	float _elapsed = 0;
	float _kickProgress = 0;
	float _previousKickProgress = 0;
	int32 _kick = -1;
	int32 _serial = 0;
	bool _guarding = false;
	bool _consumeGuard = false;
	bool _consumeAttack = false;
	bool _queued = false;
	bool _footInitialized = false;
};
