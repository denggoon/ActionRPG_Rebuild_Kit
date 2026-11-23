#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatHitTypes.h"
#include "CombatHitDetectionComponent.generated.h"

class UCharacterCombatComponent;
class UCombatHealthComponent;

struct FConfirmedCombatHit
{
	TWeakObjectPtr<AActor> _target;
	FCombatHitResult _result;
	int32 _stage = 0;
	int32 _comboCycle = INDEX_NONE;
};
DECLARE_MULTICAST_DELEGATE_OneParam(FConfirmedCombatHitEvent, FConfirmedCombatHit const&);

// 갱신된 검 위치로 타격을 검사하고, 같은 공격의 중복 피해를 막는다.
UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class ACTIONRPG_API UCombatHitDetectionComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UCombatHitDetectionComponent();
	FConfirmedCombatHitEvent _onConfirmedHit;
	void UpdateHitDetection();
	void QueueGroundImpact(FVector const& point);
	UFUNCTION(BlueprintPure, Category = "검증") int32 GetConfirmedHitCount() const { return _confirmedHits; }
	UFUNCTION(BlueprintPure, Category = "검증") int32 GetLastHitStage() const { return _lastHitStage; }
protected:
	virtual void BeginPlay() override;
private:
	void SweepBlade(FVector const& base, FVector const& tip, float const damage);
	void HitTarget(UCombatHealthComponent& health, FVector const& point, float const damage, ECombatHitSource const source = ECombatHitSource::DirectBlade);
	void ApplyGroundImpact();
	bool IsUnobstructed(FVector const& origin, FVector const& point, AActor const& target) const;
	UPROPERTY(Transient) TObjectPtr<UCharacterCombatComponent> _combat;
	TSet<TWeakObjectPtr<UCombatHealthComponent>> _hitTargets;
	FVector _previousBase = FVector::ZeroVector;
	FVector _previousTip = FVector::ZeroVector;
	FVector _groundPoint = FVector::ZeroVector;
	int32 _serial = INDEX_NONE;
	int32 _confirmedHits = 0;
	int32 _lastHitStage = 0;
	float _previousProgress = 0.0F;
	bool _hasPreviousSample = false;
	bool _groundPending = false;
};
