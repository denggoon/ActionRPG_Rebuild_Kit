#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CharacterGarmentContactComponent.generated.h"

class USkeletalMeshComponent;

// 기존 에셋 참조를 유지하기 위한 컴포넌트. 의상 보정은 현재 ABP에서 처리한다.
UCLASS(ClassGroup = (Animation), meta = (BlueprintSpawnableComponent))
class ACTIONRPG_API UCharacterGarmentContactComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCharacterGarmentContactComponent();
	virtual void BeginPlay() override;
	UFUNCTION(BlueprintCallable, Category = "의상 접촉")
	void UpdateContact() const;

	UPROPERTY(EditAnywhere, Category = "의상 접촉")
	TArray<FName> _upperLegBones;
	UPROPERTY(EditAnywhere, Category = "의상 접촉")
	TArray<FName> _lowerLegBones;
	UPROPERTY(EditAnywhere, Category = "의상 접촉")
	TArray<FName> _footBones;
	UPROPERTY(EditAnywhere, Category = "의상 접촉")
	float _upperLegRadius = 8.5F;
	UPROPERTY(EditAnywhere, Category = "의상 접촉")
	float _lowerLegRadius = 8.0F;

private:
	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> _mesh;
};
