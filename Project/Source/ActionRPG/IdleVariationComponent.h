#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IdleVariationComponent.generated.h"
class UAnimMontage;
class ACharacter;

// 조작이 없는 지상 대기 중에만 가끔 몸짓을 재생한다.
UCLASS(ClassGroup = (Animation), meta = (BlueprintSpawnableComponent))
class ACTIONRPG_API UIdleVariationComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, Category = "대기 동작") TArray<TObjectPtr<UAnimMontage>> _montages;
	UPROPERTY(EditAnywhere, Category = "대기 동작", meta = (ClampMin = "1")) float _delay = 20;
	void NotifyActivity();
	void Update(float const deltaSeconds);
	bool IsPlaying() const;
	bool Play(int32 const index);
	int32 GetLastIndex() const { return _lastIndex; }
protected:
	virtual void BeginPlay() override;
private:
	bool CanStart() const;
	TWeakObjectPtr<ACharacter> _character;
	UPROPERTY(Transient) TObjectPtr<UAnimMontage> _playing;
	float _elapsed = 0;
	int32 _lastIndex = INDEX_NONE;
};
