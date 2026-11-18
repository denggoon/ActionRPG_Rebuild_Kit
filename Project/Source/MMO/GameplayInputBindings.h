#pragma once

#include "CoreMinimal.h"
#include "InputActionValue.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "UObject/StrongObjectPtr.h"

class APlayerController;
class UEnhancedInputComponent;
class UEnhancedInputLocalPlayerSubsystem;
class UInputAction;
class UInputMappingContext;

enum class EGameplayAction : uint8
{
	MoveForward, MoveBackward, MoveLeft, MoveRight, LookX, LookY, ZoomIn, ZoomOut,
	Orbit, Attack, Target, PreviousTarget, NextTarget, JumpOrQuickStep, Dodge,
	Idle1, Idle2, Idle3, Idle4, Idle5, Idle6, Style, ResetPosition, ScreenshotMode, ScreenshotCapture, ScreenshotExit, ToggleOrientation, WorldMap, Guard, CameraPreset, SeoyoonBody, WithBody, Mannequin, Count
};

// 물리 키 조회 없이 액션의 시작·유지·해제를 한 프레임의 입력 의도로 모은다.
class FGameplayInputBindings final : public TSharedFromThis<FGameplayInputBindings>
{
public:
	void Initialize(APlayerController& controller, UEnhancedInputComponent& component);
	void Shutdown();
	void SetSuspended(bool const suspended);
	void EndFrame();
	bool Pressed(EGameplayAction const action) const;
	bool Released(EGameplayAction const action) const;
	bool Held(EGameplayAction const action) const;
	float Value(EGameplayAction const action) const;
	FVector2D Movement() const;
	bool HasActivity() const;
	bool IsMappedKey(FKey const key) const;
	bool IsReady() const;
	bool IsEngineMode() const { return _engineMode; }
	void SetEngineMode(bool const engineMode);

private:
	struct FActionState
	{
		float _value = 0;
		bool _pressed = false;
		bool _released = false;
	};
	void Clear();
	void Receive(EGameplayAction const action, FInputActionValue const& value, uint8 const event);
	TWeakObjectPtr<APlayerController> _controller;
	TWeakObjectPtr<UEnhancedInputComponent> _component;
	TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> _subsystem;
	TArray<TStrongObjectPtr<UInputAction>> _actions;
	TStrongObjectPtr<UInputMappingContext> _gameplay;
	TStrongObjectPtr<UInputMappingContext> _development;
	TArray<uint32> _handles;
	TArray<FActionState> _states;
	bool _suspended = true;
	bool _engineMode = false;
};
