#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ConsoleInputVerificationComponent.generated.h"

class ATestLevelCharacter;
class SEditableText;

UCLASS()
class ACTIONRPG_API UConsoleInputVerificationComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	void Initialize(ATestLevelCharacter& character);
private:
	void Update();
	void TypeAndHold();
	void CheckBlocked();
	void Record(bool const passed, FString const& label);
	void Finish();
	void UpdateEnhancedInput();
	TWeakObjectPtr<ATestLevelCharacter> _character;
	FTimerHandle _timer;
	FVector _position = FVector::ZeroVector;
	uint8 _style = 0;
	int32 _idleIndex = INDEX_NONE;
	int32 _phase = 0;
	int32 _checks = 0;
	float _start = 0;
	bool _passed = true;
	bool _extended = false;
	float _cameraPitch = 0;
	TSharedPtr<SEditableText> _editor;
};
