#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TargetableComponent.generated.h"

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class ACTIONRPG_API UTargetableComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, Category = "주목") bool _enabled = true;
	UPROPERTY(EditAnywhere, Category = "주목") FVector _focusOffset = FVector(0, 0, 120);
	bool IsAvailable() const;
	FVector GetFocusLocation() const;
};
