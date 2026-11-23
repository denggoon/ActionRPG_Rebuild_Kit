#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatHitTypes.h"
#include "CombatHealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FCombatHitEvent, float, damage, FVector, point, FVector, direction);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCombatHealthEvent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCombatResolvedHitEvent, FCombatHitResult const&, hit);
class UCombatDamageRules;

// 피해 처리, 체력, 자동 복구를 관리한다.
UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class ACTIONRPG_API UCombatHealthComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UCombatHealthComponent();
	UPROPERTY(EditAnywhere, Category = "체력", meta = (ClampMin = "1")) float _maximumHealth = 600.0F;
	UPROPERTY(EditAnywhere, Category = "복구") bool _autoRestore = true;
	UPROPERTY(EditAnywhere, Category = "복구", meta = (ClampMin = "0.1")) float _restoreDelay = 3.0F;
	UPROPERTY(BlueprintAssignable, Category = "체력") FCombatHitEvent _onHit;
	UPROPERTY(BlueprintAssignable, Category = "체력") FCombatResolvedHitEvent _onHitResolved;
	UPROPERTY(EditAnywhere, Category = "방향 피해") bool _allowDirectionalBonus = false;
	UPROPERTY(BlueprintAssignable, Category = "체력") FCombatHealthEvent _onDefeated;
	UPROPERTY(BlueprintAssignable, Category = "체력") FCombatHealthEvent _onRestored;
	UFUNCTION(BlueprintCallable, Category = "체력") bool ReceiveHit(float const damage, FVector const point, FVector const direction);
	bool ReceiveCombatHit(FCombatHitRequest const& request, TObjectPtr<UCombatDamageRules> const rules = {});
	UFUNCTION(BlueprintPure, Category = "체력") FCombatHitResult GetLastHit() const { return _lastHit; }
	UFUNCTION(BlueprintCallable, Category = "체력") void Restore();
	UFUNCTION(BlueprintPure, Category = "체력") float GetHealth() const { return _currentHealth; }
	UFUNCTION(BlueprintPure, Category = "체력") float GetHealthRatio() const { return _currentHealth / FMath::Max(_maximumHealth, 1.0F); }
	UFUNCTION(BlueprintPure, Category = "체력") bool IsDefeated() const { return _currentHealth <= 0.0F; }
	UFUNCTION(BlueprintPure, Category = "체력") bool IsInvulnerable() const;
	UFUNCTION(BlueprintPure, Category = "체력") int32 GetHitCount() const { return _hitCount; }
	UFUNCTION(BlueprintPure, Category = "체력") float GetTotalDamage() const { return _totalDamage; }
	UFUNCTION(BlueprintPure, Category = "복구") float GetRestoreRemaining() const;
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type const reason) override;
private:
	float _currentHealth = 600.0F;
	float _totalDamage = 0.0F;
	int32 _hitCount = 0;
	FTimerHandle _restoreTimer;
	UPROPERTY(Transient) FCombatHitResult _lastHit;
};
