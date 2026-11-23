#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Curves/CurveFloat.h"
#include "WaterContactProfile.generated.h"

class UMaterialInterface;
USTRUCT()
struct FWaterActionStyle
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere) float _radius = 65;
    UPROPERTY(EditAnywhere) float _height = 35;
    UPROPERTY(EditAnywhere) float _spread = 180;
    UPROPERTY(EditAnywhere) int32 _droplets = 18;
    UPROPERTY(EditAnywhere) float _lifetime = .7F;
};

// 캐릭터 동작의 기준 크기와 깊이 반응을 편집 데이터로 분리한다.
UCLASS()
class ACTIONRPG_API UWaterContactProfile : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere) FName _leftFoot = TEXT("LeftFoot");
    UPROPERTY(EditAnywhere) FName _rightFoot = TEXT("RightFoot");
    UPROPERTY(EditAnywhere) float _soleOffset = 13.5F;
    UPROPERTY(EditAnywhere) float _walkRadius = 18;
    UPROPERTY(EditAnywhere) float _runRadius = 28;
    UPROPERTY(EditAnywhere) float _landingRadius = 65;
    UPROPERTY(EditAnywhere) TObjectPtr<UCurveFloat> _depthRipple;
    UPROPERTY(EditAnywhere) TObjectPtr<UCurveFloat> _depthSpray;
    UPROPERTY(EditAnywhere) TObjectPtr<UCurveFloat> _movementResistance;
    UPROPERTY(EditAnywhere) TObjectPtr<UCurveFloat> _actionRipple;
    UPROPERTY(EditAnywhere) TObjectPtr<UCurveFloat> _actionSpray;
    UPROPERTY(EditAnywhere) TObjectPtr<UMaterialInterface> _sheetMaterial;
    // 도약·착지·회피·공격 순서다.
    UPROPERTY(EditAnywhere) TArray<FWaterActionStyle> _actions;
};
