#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Dom/JsonValue.h"
#include "ScreenshotModeVerificationComponent.generated.h"
class UScreenshotModeComponent;
class UTestLevelHUDWidget;
class UCameraSettingsWidget;
class ATrainingDummyActor;
class SEditableText;
UCLASS()
class ACTIONRPG_API UScreenshotModeVerificationComponent : public UActorComponent
{
	GENERATED_BODY()
protected:
	virtual void BeginPlay() override;
private:
	void Step();
	void Record(bool const passed, FString const& label);
	void Key(FKey const key, bool const pressed);
	FTimerHandle _timer;
	int32 _step = 0;
	bool _passed = true;
	FVector _location;
	double _started = 0;
	bool _cursorShown = true;
	FString _firstPath;
	TArray<TSharedPtr<FJsonValue>> _results;
	TWeakObjectPtr<UScreenshotModeComponent> _mode;
	TWeakObjectPtr<UTestLevelHUDWidget> _hud;
	UPROPERTY() TObjectPtr<ATrainingDummyActor> _spawned;
	UPROPERTY() TObjectPtr<UCameraSettingsWidget> _lateWidget;
};
