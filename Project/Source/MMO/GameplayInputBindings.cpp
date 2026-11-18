#include "GameplayInputBindings.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"

namespace
{
	TArray<FString> const ActionNames = {
		TEXT("MoveForward"), TEXT("MoveBackward"), TEXT("MoveLeft"), TEXT("MoveRight"),
		TEXT("LookX"), TEXT("LookY"), TEXT("ZoomIn"), TEXT("ZoomOut"), TEXT("Orbit"),
		TEXT("Attack"), TEXT("Target"), TEXT("PreviousTarget"), TEXT("NextTarget"),
		TEXT("JumpOrQuickStep"), TEXT("Dodge"), TEXT("Idle1"), TEXT("Idle2"), TEXT("Idle3"),
		TEXT("Idle4"), TEXT("Idle5"), TEXT("Idle6"), TEXT("Style"), TEXT("ResetPosition"),
		TEXT("ScreenshotMode"), TEXT("ScreenshotCapture"), TEXT("ScreenshotExit"), TEXT("ToggleOrientation"), TEXT("WorldMap"), TEXT("Guard"), TEXT("CameraPreset"), TEXT("SeoyoonBody"), TEXT("WithBody"), TEXT("Mannequin")
	};
}

void FGameplayInputBindings::Initialize(APlayerController& controller, UEnhancedInputComponent& component)
{
	if (_controller.Get() == &controller && _component.Get() == &component)
	{
		return;
	}
	Shutdown();
	TObjectPtr<ULocalPlayer> const player = controller.GetLocalPlayer();
	if (!IsValid(player))
	{
		return;
	}
	_controller = &controller;
	_component = &component;
	_subsystem = player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	_gameplay.Reset(LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Input/IMC_Gameplay.IMC_Gameplay")));
	_development.Reset(LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Input/IMC_Development.IMC_Development")));
	checkf(_subsystem.IsValid() && _gameplay.IsValid() && _development.IsValid(), TEXT("플레이어 입력 매핑 에셋이 필요합니다."));
	_states.SetNum(static_cast<int32>(EGameplayAction::Count));
	for (int32 index = 0; index < ActionNames.Num(); ++index)
	{
		auto const path = FString::Printf(TEXT("/Game/Input/IA_%s.IA_%s"), *ActionNames[index], *ActionNames[index]);
		_actions.Emplace(LoadObject<UInputAction>(nullptr, *path));
		checkf(_actions.Last().IsValid(), TEXT("입력 액션 누락: %s"), *path);
		auto const action = static_cast<EGameplayAction>(index);
		TWeakPtr<FGameplayInputBindings> const weak = AsShared();
		for (auto const event : {ETriggerEvent::Started, ETriggerEvent::Triggered, ETriggerEvent::Completed, ETriggerEvent::Canceled})
		{
			auto const handle = component.BindActionValueLambda(_actions.Last().Get(), event,
				[weak, action, event](FInputActionValue const& value)
				{
					if (auto const self = weak.Pin(); self.IsValid())
					{
						self->Receive(action, value, static_cast<uint8>(event));
					}
				}).GetHandle();
			_handles.Add(handle);
		}
	}
	SetSuspended(false);
	UE_LOG(LogTemp, Display, TEXT("ENHANCED_GAMEPLAY_INPUT_READY: %d 액션, 2 매핑"), _actions.Num());
}

void FGameplayInputBindings::Shutdown()
{
	_engineMode=false;
	SetSuspended(true);
	if (_component.IsValid())
	{
		for (auto const handle : _handles)
		{
			_component->RemoveBindingByHandle(handle);
		}
	}
	_handles.Reset();
	_actions.Reset();
	_states.Reset();
	_gameplay.Reset();
	_development.Reset();
	_component.Reset();
	_subsystem.Reset();
	_controller.Reset();
	_suspended = true;
}

void FGameplayInputBindings::SetSuspended(bool const suspended)
{
	if (_suspended == suspended || !_subsystem.IsValid())
	{
		return;
	}
	_suspended = suspended;
	Clear();
	FModifyContextOptions options;
	options.bForceImmediately = true;
	options.bIgnoreAllPressedKeysUntilRelease = true;
	if (suspended)
	{
		_subsystem->RemoveMappingContext(_gameplay.Get(), options);
		_subsystem->RemoveMappingContext(_development.Get(), options);
	}
	else
	{
		_subsystem->AddMappingContext(_gameplay.Get(), 0, options);
		_subsystem->AddMappingContext(_development.Get(), 10, options);
	}
}

void FGameplayInputBindings::Clear()
{
	for (auto& state : _states)
	{
		state = {};
	}
}

void FGameplayInputBindings::Receive(EGameplayAction const action, FInputActionValue const& value, uint8 const event)
{
	if (_suspended)
	{
		return;
	}
	if (_engineMode && (action==EGameplayAction::Style || action==EGameplayAction::CameraPreset || action==EGameplayAction::SeoyoonBody
		|| action==EGameplayAction::WithBody || action==EGameplayAction::Mannequin || action==EGameplayAction::ScreenshotMode || action==EGameplayAction::ScreenshotCapture || action==EGameplayAction::ToggleOrientation))
	{
		_states[static_cast<int32>(action)]={};
		return;
	}
	auto& state = _states[static_cast<int32>(action)];
	auto const trigger = static_cast<ETriggerEvent>(event);
	if (trigger == ETriggerEvent::Completed || trigger == ETriggerEvent::Canceled)
	{
		state._value = 0;
		state._released = true;
	}
	else
	{
		state._value = value.GetValueType() == EInputActionValueType::Boolean ? (value.Get<bool>() ? 1.0F : 0.0F) : value.Get<float>();
		state._pressed |= trigger == ETriggerEvent::Started;
	}
}

void FGameplayInputBindings::EndFrame()
{
	for (auto& state : _states)
	{
		state._pressed = false;
		state._released = false;
	}
}

bool FGameplayInputBindings::Pressed(EGameplayAction const action) const
{
	return _states.IsValidIndex(static_cast<int32>(action)) && _states[static_cast<int32>(action)]._pressed;
}

bool FGameplayInputBindings::Released(EGameplayAction const action) const
{
	return _states.IsValidIndex(static_cast<int32>(action)) && _states[static_cast<int32>(action)]._released;
}

float FGameplayInputBindings::Value(EGameplayAction const action) const
{
	return _states.IsValidIndex(static_cast<int32>(action)) ? _states[static_cast<int32>(action)]._value : 0;
}

bool FGameplayInputBindings::Held(EGameplayAction const action) const
{
	return !FMath::IsNearlyZero(Value(action));
}

FVector2D FGameplayInputBindings::Movement() const
{
	return FVector2D(Value(EGameplayAction::MoveForward) - Value(EGameplayAction::MoveBackward),
		Value(EGameplayAction::MoveRight) - Value(EGameplayAction::MoveLeft));
}

bool FGameplayInputBindings::HasActivity() const
{
	for (int32 index = 0; index < _states.Num(); ++index)
	{
		// 대기 동작 선택 자체는 대기를 취소할 활동으로 취급하지 않는다.
		if ((index >= static_cast<int32>(EGameplayAction::Idle1) && index <= static_cast<int32>(EGameplayAction::Idle6))
			|| (index >= static_cast<int32>(EGameplayAction::ScreenshotMode) && index != static_cast<int32>(EGameplayAction::Guard)
				&& index != static_cast<int32>(EGameplayAction::SeoyoonBody) && index != static_cast<int32>(EGameplayAction::WithBody)))
		{
			continue;
		}
		if (_states[index]._pressed || !FMath::IsNearlyZero(_states[index]._value))
		{
			return true;
		}
	}
	return false;
}

bool FGameplayInputBindings::IsMappedKey(FKey const key) const
{
	for (TObjectPtr<UInputMappingContext> const context : {_gameplay.Get(), _development.Get()})
	{
		if (IsValid(context) && context->GetMappings().ContainsByPredicate([key](FEnhancedActionKeyMapping const& mapping)
		{
			return mapping.Key == key;
		}))
		{
			return true;
		}
	}
	return false;
}

bool FGameplayInputBindings::IsReady() const
{
	return _component.IsValid() && _subsystem.IsValid() && _actions.Num() == static_cast<int32>(EGameplayAction::Count);
}

void FGameplayInputBindings::SetEngineMode(bool const engineMode)
{
	_engineMode=engineMode;
	Clear();
}
