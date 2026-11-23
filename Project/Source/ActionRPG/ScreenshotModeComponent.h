#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Layout/Visibility.h"
#include "ScreenshotModeComponent.generated.h"

class SWidget;
class UPrimitiveComponent;
class AHUD;
class UTestLevelHUDWidget;

// 표시 계층을 숨기되 UI 데이터와 게임 진행은 유지한다.
UCLASS(ClassGroup = (Camera))
class ACTIONRPG_API UScreenshotModeComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UScreenshotModeComponent();
	bool IsScreenshotActive() const { return _active; }
	bool IsCapturing() const { return _capturePending || _captureQueued; }
	FString GetLastCapturePath() const { return _lastCapturePath; }
	FString GetLastResult() const { return _lastResult; }
	bool SetScreenshotActive(bool const active);
	bool RequestCapture();
	void RegisterVisualActor(TObjectPtr<AActor> const actor);
	void Initialize(UTestLevelHUDWidget& hud);
	void Update();
protected:
	virtual void EndPlay(EEndPlayReason::Type const reason) override;
private:
	TWeakObjectPtr<UTestLevelHUDWidget> _hud;
	bool _active = false;
	bool _cursorShown = true;
	bool _clickEvents = false;
	bool _mouseOverEvents = false;
	bool _screenMessages = true;
	bool _hudShown = true;
	bool _captureQueued = false;
	bool _capturePending = false;
	bool _exitAfterCapture = false;
	uint64 _captureFrame = 0;
	double _captureStarted = 0;
	double _lastRequest = -10;
	FString _lastCapturePath;
	FString _lastResult;
	TWeakPtr<SWidget> _layer;
	TWeakPtr<SWidget> _previousFocus;
	EVisibility _previousVisibility = EVisibility::SelfHitTestInvisible;
	TWeakObjectPtr<AHUD> _previousHud;
	TMap<TWeakObjectPtr<UPrimitiveComponent>, bool> _hiddenVisuals;
	FDelegateHandle _spawnHandle;
	FDelegateHandle _processedHandle;
	void CaptureProcessed();
};
