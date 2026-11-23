#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProximityLiftGate.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UBoxComponent;

// 거리 차이를 두고 개폐하여 문 앞에서 움직여도 반복해서 닫히지 않는다.
UCLASS()
class ACTIONRPG_API AProximityLiftGate : public AActor
{
	GENERATED_BODY()
public:
	AProximityLiftGate();
	virtual void Tick(float const deltaSeconds) override;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="게이트") TObjectPtr<USceneComponent> _root;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="게이트") TObjectPtr<UStaticMeshComponent> _frame;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="게이트") TObjectPtr<UStaticMeshComponent> _door;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="게이트") TObjectPtr<UBoxComponent> _doorCollision;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="게이트", meta=(ClampMin="50")) float _openDistance = 450.0F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="게이트", meta=(ClampMin="50")) float _closeDistance = 650.0F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="게이트", meta=(ClampMin="0")) float _liftHeight = 260.0F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="게이트", meta=(ClampMin="0.1")) float _travelTime = 0.85F;
	UFUNCTION(BlueprintPure, Category="게이트") float GetOpenAmount() const { return _openAmount; }
protected:
	virtual void BeginPlay() override;
private:
	FVector _closedPosition = FVector::ZeroVector;
	FVector _entrancePosition = FVector::ZeroVector;
	float _openAmount = 0.0F;
	bool _wantsOpen = false;
#if !UE_BUILD_SHIPPING
	void VerifyOperation(float const deltaSeconds);
	float _verificationAge = 0.0F;
	int32 _verificationStage = 0;
	bool _verificationPassed = true;
	bool _verify = false;
#endif
};
