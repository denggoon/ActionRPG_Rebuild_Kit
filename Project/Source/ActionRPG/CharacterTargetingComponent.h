#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CharacterTargetingComponent.generated.h"
class UTargetableComponent;
class UCharacterTargetingSettings;
class APlayerController;

// 선택은 입력 시에만 수행하고, 유지 중에는 현재 대상의 거리와 가림만 검사한다.
UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class ACTIONRPG_API UCharacterTargetingComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, Category = "주목") TObjectPtr<UCharacterTargetingSettings> _settings;
	bool IsLocked() const;
	TWeakObjectPtr<UTargetableComponent> GetTarget() const { return _target; }
	FVector GetFocusLocation() const;
	FVector GetForward() const;
	void Toggle();
	void Release();
	bool Select(UTargetableComponent& target);
	void SwitchTarget(bool const previous);
	void Update(float const deltaSeconds);
	bool UsesHoldMode() const { return _holdMode; }
	void ToggleHoldMode() { _holdMode = !_holdMode; }
protected:
	virtual void BeginPlay() override;
private:
	bool _holdMode = false;
	TArray<TWeakObjectPtr<UTargetableComponent>> Candidates() const;
	bool CanSee(UTargetableComponent const& target) const;
	TWeakObjectPtr<UTargetableComponent> _target;
	float _invalidTime = 0;
};
