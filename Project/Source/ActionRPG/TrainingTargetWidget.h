#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CombatHitTypes.h"
#include "TrainingTargetWidget.generated.h"

class UCombatHealthComponent;
class UProgressBar;
class UTextBlock;

USTRUCT()
struct FTrainingDamageLabel
{
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<UTextBlock> _text;
	UPROPERTY() TObjectPtr<UTextBlock> _bonus;
	float _age = 1.0F;
};

// 표적 상태를 표시하고, 피해 숫자 위젯을 재사용한다.
UCLASS()
class ACTIONRPG_API UTrainingTargetWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	void InitializeTarget(UCombatHealthComponent& health);
	void ShowDamage(float const damage);
	void ShowHit(FCombatHitResult const& hit);
protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(FGeometry const& geometry, float const deltaSeconds) override;
private:
	TWeakObjectPtr<UCombatHealthComponent> _health;
	UPROPERTY(Transient) TObjectPtr<UProgressBar> _bar;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> _status;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> _title;
	UPROPERTY(Transient) TArray<FTrainingDamageLabel> _numbers;
	int32 _nextNumber = 0;
};
