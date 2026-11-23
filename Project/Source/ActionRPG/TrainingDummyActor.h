#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CombatHitTypes.h"
#include "TrainingDummyActor.generated.h"

class UCombatHealthComponent;
class USceneComponent;
class UBoxComponent;
class UStaticMeshComponent;
class UWidgetComponent;
class UTrainingTargetWidget;
class UMaterialInstanceDynamic;

// 훈련용 표적. 체력과 타격 판정은 공통 컴포넌트에서 처리한다.
UCLASS()
class ACTIONRPG_API ATrainingDummyActor : public AActor
{
	GENERATED_BODY()
public:
	ATrainingDummyActor();
	virtual void Tick(float const deltaSeconds) override;
	UFUNCTION(BlueprintCallable, Category = "배치") bool SnapToGround();
	void SetFacingIndicatorVisible(bool const visible);
protected:
	virtual void BeginPlay() override;
private:
	UFUNCTION() void OnHit(float const damage, FVector const point, FVector const direction);
	UFUNCTION() void OnHitResolved(FCombatHitResult const& hit);
	UFUNCTION() void OnDefeated();
	UFUNCTION() void OnRestored();
	UPROPERTY(VisibleAnywhere, Category = "체력") TObjectPtr<UCombatHealthComponent> _health;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> _root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> _pivot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> _hitbox;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UWidgetComponent> _statusWidget;
	UPROPERTY(VisibleAnywhere) TArray<TObjectPtr<UStaticMeshComponent>> _pieces;
	UPROPERTY(VisibleAnywhere) TArray<TObjectPtr<UStaticMeshComponent>> _frontIndicators;
	UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> _materials;
	UPROPERTY(Transient) TObjectPtr<UTrainingTargetWidget> _status;
	float _hitAge = 1.0F;
	FVector2D _bend = FVector2D::ZeroVector;
	bool _facingVisible = false;
};
