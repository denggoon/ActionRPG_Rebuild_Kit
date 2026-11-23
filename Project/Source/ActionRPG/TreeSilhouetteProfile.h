#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "TreeSilhouetteProfile.generated.h"
class UStaticMesh;
USTRUCT()
struct FTreeSilhouetteShape
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<UStaticMesh> _mesh;
    UPROPERTY() FBox _crown = FBox(ForceInit);
};

// 이동 충돌과 별도로 나무 잎의 렌더 영역만 보관한다.
UCLASS()
class ACTIONRPG_API UTreeSilhouetteProfile : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY() TArray<FTreeSilhouetteShape> _shapes;
};
