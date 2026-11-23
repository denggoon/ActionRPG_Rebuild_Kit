#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatEffectsComponent.generated.h"

class ACharacter;
class UCharacterAttackSet;
class UProceduralMeshComponent;
class UCharacterGuardComponent;

// 메시를 재사용해 검 궤적과 착지 충격 효과를 표시한다.
UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class ACTIONRPG_API UCombatEffectsComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UCombatEffectsComponent();
	void Initialize(ACharacter& character, UCharacterAttackSet const& settings);
	void SetSwingActive(bool const active);
	void UpdateEffects(FTransform const& weapon, float const delta);
	void PlayGroundImpact(float const strength);
	UFUNCTION(BlueprintPure, Category = "공격 연출") int32 GetSwingCount() const { return _swingCount; }
	UFUNCTION(BlueprintPure, Category = "공격 연출") int32 GetImpactCount() const { return _impactCount; }
	UFUNCTION(BlueprintPure, Category = "공격 연출") int32 GetTrailSampleCount() const { return _samples.Num(); }
	UFUNCTION(BlueprintPure, Category = "공격 연출") int32 GetActiveImpactCount() const { return _impacts.Num(); }
	UFUNCTION(BlueprintPure, Category = "공격 연출") bool AreMaterialsReady() const;
	int32 GetKickTrailSampleCount() const { return _kickSamples.Num(); }
	int32 GetKickBurstCount() const { return _kickBurstCount; }
	int32 GetKickTrailCount() const { return _kickTrailCount; }
	int32 GetKickVertexCount() const { return _kickVertexCount; }
	UFUNCTION(BlueprintPure, Category = "공격 연출") FVector GetLastImpactLocation() const { return _lastImpactLocation; }
private:
	void UpdateKickEffects(float const delta);
	struct FKickSample
	{
		FVector _inner;
		FVector _outer;
		float _age = 0;
	};
	struct FKickBurst
	{
		FVector _position;
		FVector _direction;
		float _scale = 1;
		float _age = 0;
	};
	TWeakObjectPtr<UCharacterGuardComponent> _guard;
	TArray<FKickSample> _kickSamples;
	TArray<FKickBurst> _kickBursts;
	int32 _lastKickStage = 0;
	int32 _kickBurstCount = 0;
	int32 _kickTrailCount = 0;
	int32 _kickVertexCount = 0;
	bool _kickBurstPlayed = false;
	struct FBladeSample
	{
		FVector _base;
		FVector _tip;
		float _age = 0.0F;
	};
	struct FImpact
	{
		FVector _position;
		FQuat _rotation;
		float _strength = 1.0F;
		float _age = 0.0F;
	};
	UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> _mesh;
	TWeakObjectPtr<ACharacter> _character;
	TArray<FBladeSample> _samples;
	TArray<FImpact> _impacts;
	bool _swingActive = false;
	bool _sampling = false;
	bool _hasGeometry = false;
	bool _materialsReady = false;
	int32 _swingCount = 0;
	int32 _impactCount = 0;
	FVector _lastImpactLocation = FVector::ZeroVector;
	float _impactForwardOffset = 65.0F;
};
