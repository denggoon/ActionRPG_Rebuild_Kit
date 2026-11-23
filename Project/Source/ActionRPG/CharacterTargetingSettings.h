#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CharacterTargetingSettings.generated.h"

UCLASS(BlueprintType)
class ACTIONRPG_API UCharacterTargetingSettings : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "주목") float _acquireDistance = 1200;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "주목") float _releaseDistance = 1500;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "주목") float _occlusionGrace = 0.5F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "주목") float _movementSpeed = 180;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "주목") bool _holdMode = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "카메라") float _transitionSpeed = 7;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "카메라") float _cameraDistance = 480;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "카메라") float _maximumCameraDistance = 1050;
};
