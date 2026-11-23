#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CharacterAttackSet.generated.h"

class UAnimMontage;
class UStaticMesh;
class UMaterialInterface;
class UCombatDamageRules;

USTRUCT(BlueprintType)
struct FCharacterAttackStage
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimMontage> _montage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float _movementCancelStart = 0.85F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float _weaponAppearAt = 0.08F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float _trailStart = 0.2F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float _trailEnd = 0.8F;
	// 준비·휘두르기·회복의 재생 속도를 따로 조절한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.1")) float _windupPlayRate = 1.0F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.1")) float _swingPlayRate = 1.0F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.1")) float _recoveryPlayRate = 1.0F;
	// 전진은 이동 입력과 분리된 타격 동작이며, 거리는 cm 단위다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0")) float _advanceDistance = 0.0F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0", ClampMax = "1")) float _advanceStart = 0.15F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0", ClampMax = "1")) float _advanceEnd = 0.55F;
};

// 캐릭터별 공격 모션과 무기 설정.
UCLASS(BlueprintType)
class ACTIONRPG_API UCharacterAttackSet : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimMontage> _airRaiseMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "타격") TObjectPtr<UCombatDamageRules> _damageRules;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimMontage> _airStrikeMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimMontage> _airHoldMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0")) float _airRecoveryDuration = 0.35F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "1")) float _airDiveSpeed = 1500.0F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "1")) float _airLiftSpeed = 350.0F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "1")) float _airLiftHeight = 20.0F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FCharacterAttackStage> _stages;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> _weaponMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> _sparkMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UMaterialInterface> _sparkMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UMaterialInterface> _attackGlowMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UMaterialInterface> _attackDustMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UMaterialInterface> _attackImpactMaterial;
	// 착지 위치에서 검 접촉점까지의 전방 거리(cm).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0")) float _groundImpactForwardOffset = 65.0F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName _rightHandBone = TEXT("RightHand");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName _leftHandBone = TEXT("LeftHand");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName _rightForearmBone = TEXT("RightForeArm");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName _leftForearmBone = TEXT("LeftForeArm");
	// 허수아비 훈련에서 사용하는 기본 피해량.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "타격") TArray<float> _trainingDamage = {100.0F, 120.0F, 180.0F};
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "타격", meta = (ClampMin = "0")) float _airTrainingDamage = 220.0F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "타격", meta = (ClampMin = "1")) float _bladeTraceRadius = 12.0F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "타격", meta = (ClampMin = "1")) float _slamTraceRadius = 130.0F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float _palmOffset = 5.0F;
	UPROPERTY(EditAnywhere) FVector _rightPalmLocal = FVector(2.6,0,13);
	UPROPERTY(EditAnywhere) FVector _leftPalmLocal = FVector(-2.6,0,12);
	UPROPERTY(EditAnywhere) FVector _rightGripAxis = FVector(0,-1,0);
	UPROPERTY(EditAnywhere) FVector _leftGripAxis = FVector(0,-1,0);
	UPROPERTY(EditAnywhere) FVector _gripForward = FVector(0,0,1);
	UPROPERTY(EditAnywhere) float _gripSpacing = 11;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float _summonDuration = 0.12F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float _dismissDuration = 0.18F;
};
