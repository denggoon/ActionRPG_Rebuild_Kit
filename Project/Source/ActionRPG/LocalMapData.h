#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LocalMapData.generated.h"
class UTexture2D;
class UMaterialInterface;

UCLASS()
class ACTIONRPG_API ULocalMapData : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere) FString _title = TEXT("성곽 마을");
    UPROPERTY(EditAnywhere) FVector2D _minimum;
    UPROPERTY(EditAnywhere) float _worldSize = 1;
    UPROPERTY(EditAnywhere) TObjectPtr<UTexture2D> _texture;
    UPROPERTY(EditAnywhere) TObjectPtr<UMaterialInterface> _minimapMaterial;
    FVector2D WorldToUV(FVector const& location) const
    {
        return {(location.Y-_minimum.Y)/_worldSize,1-(location.X-_minimum.X)/_worldSize};
    }
    FVector UVToWorld(FVector2D const& uv) const
    {
        return {_minimum.X+(1-uv.Y)*_worldSize,_minimum.Y+uv.X*_worldSize,0};
    }
};
