#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InputCoreTypes.h"
#include "InputModeVerificationComponent.generated.h"
class ATestLevelCharacter;
class SEditableText;
class UInputHelpWidget;
class UAnimInstance;

UCLASS()
class ACTIONRPG_API UInputModeVerificationComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UInputModeVerificationComponent();
	virtual void BeginPlay() override;
private:
	void Update();
	void Key(FKey const key,bool const down,bool const repeat=false) const;
	void Tap(FKey const key) const;
	void Check(FString const& name,bool const passed);
	void Capture(FString const& name) const;
	void Finish();
	FTimerHandle _timer;
	TWeakObjectPtr<ATestLevelCharacter> _character;
	TWeakObjectPtr<UAnimInstance> _mannequinPose;
	TSharedPtr<SEditableText> _edit;
	UPROPERTY(Transient) TObjectPtr<UInputHelpWidget> _help;
	TArray<FString> _checks;
	bool _passed=true;
	int32 _step=0;
	float _elapsed=0;
	int32 _viewMode=0;
	int32 _style=0;
	FString _camera;
	float _health=0;
	FIntPoint _viewportSize;
};
