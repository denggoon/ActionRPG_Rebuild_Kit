#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PlayerCharacterProfile.generated.h"

class USkeletalMesh;
class UAnimInstance;
class UAnimSequence;
class UAnimMontage;
class UCharacterAttackSet;
class UCharacterGuardSettings;
class UMaterialInterface;
class UTexture2D;

USTRUCT(BlueprintType)
struct FPlayerMaterialStyle
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere) TObjectPtr<UMaterialInterface> _original;
	UPROPERTY(EditAnywhere) TObjectPtr<UMaterialInterface> _cel;
	UPROPERTY(EditAnywhere) TObjectPtr<UMaterialInterface> _mobile;
	UPROPERTY(EditAnywhere) TObjectPtr<UMaterialInterface> _painted;
};

// 같은 플레이어의 상태를 유지하면서 교체할 표현 자료다.
UCLASS(BlueprintType)
class ACTIONRPG_API UPlayerCharacterProfile : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere) FName _id;
	UPROPERTY(EditAnywhere) FText _displayName;
	UPROPERTY(EditAnywhere) TObjectPtr<USkeletalMesh> _mesh;
	UPROPERTY(EditAnywhere) TSubclassOf<UAnimInstance> _animationClass;
	UPROPERTY(EditAnywhere) TObjectPtr<UAnimSequence> _idle;
	UPROPERTY(EditAnywhere) TObjectPtr<UAnimSequence> _run;
	UPROPERTY(EditAnywhere) TObjectPtr<UAnimSequence> _jump;
	UPROPERTY(EditAnywhere) TObjectPtr<UCharacterAttackSet> _attacks;
	UPROPERTY(EditAnywhere) TObjectPtr<UCharacterGuardSettings> _guard;
	UPROPERTY(EditAnywhere) TObjectPtr<UAnimMontage> _standingDodge;
	UPROPERTY(EditAnywhere) TObjectPtr<UAnimMontage> _movingDodge;
	UPROPERTY(EditAnywhere) TArray<TObjectPtr<UAnimMontage>> _quickSteps;
	UPROPERTY(EditAnywhere) TArray<TObjectPtr<UAnimMontage>> _idleVariations;
	UPROPERTY(EditAnywhere) TArray<FPlayerMaterialStyle> _materials;
	UPROPERTY(EditAnywhere) TObjectPtr<UTexture2D> _thumbnail;
	UPROPERTY(EditAnywhere) float _soleOffset = 13.5F;
	UPROPERTY(EditAnywhere) FTransform _meshTransform = FTransform(FRotator(0,-90,0),FVector(0,0,-138),FVector(1.6));
};
