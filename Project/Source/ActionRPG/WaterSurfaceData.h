#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WaterSurfaceData.generated.h"
class UStaticMesh;
class UMaterialInterface;
class UWaterContactProfile;

USTRUCT()
struct FWaterSurfaceTriangle
{
    GENERATED_BODY()
    UPROPERTY() FVector _a = FVector::ZeroVector;
    UPROPERTY() FVector _b = FVector::ZeroVector;
    UPROPERTY() FVector _c = FVector::ZeroVector;
};

// 편집 시 스플라인 변형을 적용한 수면 삼각형만 보관한다.
UCLASS()
class ACTIONRPG_API UWaterSurfaceData : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY() FString _level;
    UPROPERTY() TObjectPtr<UStaticMesh> _effectPlane;
    UPROPERTY() TObjectPtr<UMaterialInterface> _ringMaterial;
    UPROPERTY() TObjectPtr<UMaterialInterface> _dropletMaterial;
    UPROPERTY(EditAnywhere) TObjectPtr<UWaterContactProfile> _contactProfile;
    UPROPERTY() TArray<FWaterSurfaceTriangle> _triangles;
    UPROPERTY() TArray<FString> _sources;
};
