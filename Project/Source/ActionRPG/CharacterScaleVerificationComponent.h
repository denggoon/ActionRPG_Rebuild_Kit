#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CharacterScaleVerificationComponent.generated.h"
class ATestLevelCharacter;
class AAmbientNpcActor;

// 명시적인 검사 실행에서만 크기 비교와 이동·무기 검사를 수행한다.
UCLASS()
class ACTIONRPG_API UCharacterScaleVerificationComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	void Initialize(ATestLevelCharacter& character);
private:
	void Update();
	void Record(bool const passed, FString const& description);
	TWeakObjectPtr<ATestLevelCharacter> _character;
	UPROPERTY(Transient) TObjectPtr<AAmbientNpcActor> _comparison;
	FTimerHandle _timer;
	TArray<FString> _reports;
	FVector _origin;
	float _start = 0;
	float _maximumJumpHeight = 0;
	int32 _stage = 0;
	bool _weaponVerified = false;
	bool _passed = true;
};
