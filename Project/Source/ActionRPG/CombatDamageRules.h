#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CombatDamageRules.generated.h"

UCLASS(BlueprintType)
class ACTIONRPG_API UCombatDamageRules : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "방향 판정", meta = (ClampMin = "0", ClampMax = "179")) float _frontHalfAngle = 60;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "방향 판정", meta = (ClampMin = "0", ClampMax = "180")) float _rearStartAngle = 135;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "방향 피해", meta = (ClampMin = "1")) float _sideMultiplier = 1.15F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "방향 피해", meta = (ClampMin = "1")) float _rearMultiplier = 1.30F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "적용 범위") bool _directBladeBonus = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "적용 범위") bool _groundImpactBonus = false;
};
