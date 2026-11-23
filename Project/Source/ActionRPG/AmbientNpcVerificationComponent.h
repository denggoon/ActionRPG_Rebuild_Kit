#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AmbientNpcVerificationComponent.generated.h"
class ATestLevelCharacter;
class AAmbientNpcActor;
class ACameraActor;
UCLASS()
class ACTIONRPG_API UAmbientNpcVerificationComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	void Initialize(ATestLevelCharacter& character);
private:
	void Update();
	void Record(bool const result, FString const& name);
	void Finish();
	TWeakObjectPtr<ATestLevelCharacter> _character;
	UPROPERTY(Transient) TArray<TObjectPtr<AAmbientNpcActor>> _npcs;
	FTimerHandle _timer;
	float _start = 0;
	int32 _index = 0;
	int32 _phase = 0;
	int32 _checks = 0;
	bool _passed = true;
	bool _sawGreeting = false;
	float _peakGreetingWeight = 0;
	UPROPERTY(Transient) TObjectPtr<ACameraActor> _camera;
	TSet<FName> _capturedRoles;
	FName _captureRole;
	float _captureResumeTime = 0;
	TSet<FName> _capturedWaveRoles;
	FName _waveCaptureRole;
};
