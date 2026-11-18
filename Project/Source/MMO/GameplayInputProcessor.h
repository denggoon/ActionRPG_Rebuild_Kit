#pragma once

#include "CoreMinimal.h"
#include "Framework/Application/IInputProcessor.h"
#include "GameFramework/PlayerInput.h"

class APlayerController;
class UUserWidget;
class FGameplayInputBindings;

// 플레이 중 조작 키가 HUD의 포커스 이동과 버튼 실행으로 소비되지 않게 한다.
class FGameplayInputProcessor final : public IInputProcessor
{
public:
	FGameplayInputProcessor(APlayerController& controller, UUserWidget& hud, TSharedRef<FGameplayInputBindings> const bindings);
	virtual ~FGameplayInputProcessor() override;
	virtual void Tick(float const deltaSeconds, FSlateApplication& application, TSharedRef<ICursor> cursor) override;
	virtual bool HandleKeyDownEvent(FSlateApplication& application, FKeyEvent const& event) override;
	virtual bool HandleKeyUpEvent(FSlateApplication& application, FKeyEvent const& event) override;
private:
	bool RouteKey(FSlateApplication& application, FKeyEvent const& event, bool const pressed);
	void CaptureDebugBindings();
	void ToggleMode(FSlateApplication& application);
	bool IsEngineMode() const;
	FString EngineCommand(FKeyEvent const& event) const;
	TWeakObjectPtr<APlayerController> _controller;
	TWeakObjectPtr<UUserWidget> _hud;
	TWeakPtr<FGameplayInputBindings> _bindings;
	TWeakObjectPtr<UPlayerInput> _playerInput;
	TArray<FKeyBind> _originalDebugBindings;
	TSet<FKey> _heldKeys;
	TSet<FKey> _suppressedKeys;
	int32 _savedViewMode = INDEX_NONE;
	bool _f12Held = false;
};
