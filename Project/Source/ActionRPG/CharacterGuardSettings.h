#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CharacterGuardSettings.generated.h"

class UAnimMontage;

USTRUCT(BlueprintType)
struct FGuardKickStage
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere) TObjectPtr<UAnimMontage> _montage;
	UPROPERTY(EditAnywhere) FName _foot = TEXT("RightFoot");
	UPROPERTY(EditAnywhere, meta=(ClampMin="0")) float _damage = 24;
	UPROPERTY(EditAnywhere, meta=(ClampMin="0.01", ClampMax="1")) float _hitStart = .25F;
	UPROPERTY(EditAnywhere, meta=(ClampMin="0.01", ClampMax="1")) float _hitEnd = .55F;
	UPROPERTY(EditAnywhere, meta=(ClampMin="0", ClampMax="1")) float _queueStart = .15F;
	UPROPERTY(EditAnywhere, meta=(ClampMin="0", ClampMax="1")) float _queueEnd = .9F;
	UPROPERTY(EditAnywhere, meta=(ClampMin="0.1", ClampMax="6")) float _windupPlayRate = 2.4F;
	UPROPERTY(EditAnywhere, meta=(ClampMin="0.1", ClampMax="6")) float _swingPlayRate = 2.8F;
	UPROPERTY(EditAnywhere, meta=(ClampMin="0.1", ClampMax="6")) float _recoveryPlayRate = 2.6F;
	UPROPERTY(EditAnywhere, meta=(ClampMin="0.1", ClampMax="6")) float _chainedWindupPlayRate = 3.8F;
	// 첫 타의 유효 판정이 끝난 뒤에만 회복을 줄여 다음 타로 연결한다.
	UPROPERTY(EditAnywhere, meta=(ClampMin="0", ClampMax="1")) float _chainAt = .64F;
	// 발이 뻗은 구간만 늘리며 준비와 회수의 기존 속도는 유지한다.
	UPROPERTY(EditAnywhere, meta=(ClampMin="0", ClampMax="0.3")) float _extensionExtraSeconds = 0;
	UPROPERTY(EditAnywhere, meta=(ClampMin="0", ClampMax="1")) float _extensionCenter = .46F;
	UPROPERTY(EditAnywhere, meta=(ClampMin="0.01", ClampMax="0.15")) float _extensionHalfWidth = .04F;
};

// 전투 밸런스와 모션 연결을 화면 표현 설정에서 분리한다.
UCLASS(BlueprintType)
class ACTIONRPG_API UCharacterGuardSettings : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, meta=(ClampMin="0", ClampMax="180")) float _halfAngle = 60;
	UPROPERTY(EditAnywhere, meta=(ClampMin="0", ClampMax="1")) float _damageReduction = .7F;
	UPROPERTY(EditAnywhere, meta=(ClampMin="0")) float _activationTime = .18F;
	UPROPERTY(EditAnywhere, meta=(ClampMin="0.01")) float _entryDuration = .5F;
	UPROPERTY(EditAnywhere, meta=(ClampMin="1")) float _movementSpeed = 105;
	UPROPERTY(EditAnywhere, meta=(ClampMin="1")) float _footRadius = 14;
	UPROPERTY(EditAnywhere) TArray<FGuardKickStage> _kicks;
};
