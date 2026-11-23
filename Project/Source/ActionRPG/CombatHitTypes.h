#pragma once
#include "CoreMinimal.h"
#include "CombatHitTypes.generated.h"

UENUM(BlueprintType)
enum class ECombatHitPosition : uint8
{
	None, Front, Side, Rear
};

UENUM(BlueprintType)
enum class ECombatHitSource : uint8
{
	DirectBlade, GroundImpact, Kick
};

USTRUCT(BlueprintType)
struct FCombatHitRequest
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool _guardable = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float _baseDamage = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector _attackerPosition = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector _point = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector _direction = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 _attackSerial = INDEX_NONE;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ECombatHitSource _source = ECombatHitSource::DirectBlade;
};

USTRUCT(BlueprintType)
struct FCombatHitResult
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly) bool _guarded = false;
	UPROPERTY(BlueprintReadOnly) float _preventedDamage = 0;
	UPROPERTY(BlueprintReadOnly) float _baseDamage = 0;
	UPROPERTY(BlueprintReadOnly) float _multiplier = 1;
	UPROPERTY(BlueprintReadOnly) float _calculatedDamage = 0;
	UPROPERTY(BlueprintReadOnly) float _appliedDamage = 0;
	UPROPERTY(BlueprintReadOnly) ECombatHitPosition _position = ECombatHitPosition::None;
	UPROPERTY(BlueprintReadOnly) ECombatHitSource _source = ECombatHitSource::DirectBlade;
	UPROPERTY(BlueprintReadOnly) FVector _point = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly) FVector _direction = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly) int32 _attackSerial = INDEX_NONE;
};
