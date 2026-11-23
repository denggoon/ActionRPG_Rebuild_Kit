#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WeaponPresentationComponent.generated.h"

class ACharacter;
class UCharacterAttackSet;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UCombatEffectsComponent;
class UCombatHitDetectionComponent;

// 양손 위치에 무기를 맞추고 소환·소멸 효과를 표시한다.
UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class ACTIONRPG_API UWeaponPresentationComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UWeaponPresentationComponent();
	void Initialize(ACharacter& character, UCharacterAttackSet& settings);
	void SetCharacterSettings(UCharacterAttackSet& settings);
	void Summon();
	void Dismiss();
	float GetVisibilityAmount() const { return _visibility; }
	void SetSwingActive(bool const active);
	void PlayGroundImpact(float const strength);
	bool GetBladeSegment(FVector& base, FVector& tip) const;
	bool GetGroundImpactPoint(FVector& point) const;
protected:
	virtual void EndPlay(EEndPlayReason::Type const reason) override;
private:
	void UpdatePresentation();
	void UpdateGrip();
	UPROPERTY(Transient) TObjectPtr<UCharacterAttackSet> _settings;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> _weapon;
	UPROPERTY(Transient) TObjectPtr<UInstancedStaticMeshComponent> _sparks;
	UPROPERTY(Transient) TObjectPtr<UPointLightComponent> _flash;
	UPROPERTY(Transient) TObjectPtr<UCombatEffectsComponent> _effects;
	UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> _materials;
	TWeakObjectPtr<ACharacter> _character;
	TWeakObjectPtr<UCombatHitDetectionComponent> _hitDetection;
	TArray<FVector> _sparkSeeds;
	float _visibility = 0.0F;
	float _targetVisibility = 0.0F;
	float _flashAge = 1.0F;
	FTimerHandle _updateTimer;
};
