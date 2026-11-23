#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AmbientNpcActor.generated.h"

class USkeletalMeshComponent;
class UAnimMontage;
class UCapsuleComponent;

// 배치된 주민의 대기와 근접 인사를 담당한다.
UCLASS()
class ACTIONRPG_API AAmbientNpcActor : public AActor
{
	GENERATED_BODY()
public:
	AAmbientNpcActor();
	virtual void Tick(float const deltaSeconds) override;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "주민") TObjectPtr<USkeletalMeshComponent> _mesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "주민") TObjectPtr<UCapsuleComponent> _body;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "주민") bool _seated = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "주민") TArray<TObjectPtr<UAnimMontage>> _greetings;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "주민", meta = (ClampMin = "1")) float _greetDistance = 500.0F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "주민", meta = (ClampMin = "1")) float _rearmDistance = 700.0F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "주민", meta = (ClampMin = "0")) float _greetCooldown = 8.0F;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "주민|확인") int32 _greetingCount = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "주민|확인") int32 _lastGreeting = INDEX_NONE;
private:
	bool _armed = true;
	float _cooldownRemaining = 0.0F;
};
