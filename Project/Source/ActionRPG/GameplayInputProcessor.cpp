#include "GameplayInputProcessor.h"
#include "TestLevelHUDWidget.h"
#include "GameplayInputPolicy.h"
#include "GameplayInputBindings.h"
#include "ScreenshotModeComponent.h"
#include "GameFramework/Pawn.h"
#include "Blueprint/UserWidget.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/SViewport.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
	bool IsFunctionBank(FKey const key)
	{
		static TSet<FKey> const keys{EKeys::F1,EKeys::F2,EKeys::F3,EKeys::F4,EKeys::F5,EKeys::F6,EKeys::F7,EKeys::F8,EKeys::F9,EKeys::F10};
		return keys.Contains(key);
	}

	bool ModalOwnsInput(UTestLevelHUDWidget const& hud)
	{
		return hud.IsSettingsPanelOpen() || hud.IsInputHelpOpen() || hud.IsWorldMapOpen() || hud.IsScreenshotModeActive();
	}
}

FGameplayInputProcessor::FGameplayInputProcessor(APlayerController& controller, UUserWidget& hud, TSharedRef<FGameplayInputBindings> const bindings)
	: _controller(&controller), _hud(&hud), _bindings(bindings)
{
	bindings->SetEngineMode(false);
	CaptureDebugBindings();
}

FGameplayInputProcessor::~FGameplayInputProcessor()
{
	if (_controller.IsValid() && _savedViewMode!=INDEX_NONE && IsValid(_controller->GetWorld()))
	{
		if (auto const viewport=_controller->GetWorld()->GetGameViewport(); IsValid(viewport))
		{
			viewport->SetViewMode(static_cast<EViewModeIndex>(_savedViewMode));
		}
	}
	if (_playerInput.IsValid())
	{
		_playerInput->DebugExecBindings=_originalDebugBindings;
	}
	if (auto const bindings=_bindings.Pin(); bindings.IsValid())
	{
		bindings->SetEngineMode(false);
	}
}

bool FGameplayInputProcessor::IsEngineMode() const
{
	auto const bindings=_bindings.Pin();
	return bindings.IsValid() && bindings->IsEngineMode();
}

void FGameplayInputProcessor::CaptureDebugBindings()
{
	auto const input=_controller.IsValid() ? _controller->PlayerInput : nullptr;
	if (!IsValid(input))
	{
		return;
	}
	if (_playerInput.Get()!=input)
	{
		if (_playerInput.IsValid())
		{
			_playerInput->DebugExecBindings=_originalDebugBindings;
		}
		_playerInput=input;
		_originalDebugBindings=input->DebugExecBindings;
	}
	// 입력을 다시 PlayerInput에 전달할 때 엔진 명령이 중복 실행되는 경로를 막는다.
	// 원래 배정은 별도로 보존하고 언리얼 모드의 명시적인 키 입력에서만 실행한다.
	for (auto& binding : input->DebugExecBindings)
	{
		binding.bDisabled=true;
	}
}

void FGameplayInputProcessor::Tick(float const deltaSeconds,FSlateApplication& application,TSharedRef<ICursor> cursor)
{
	CaptureDebugBindings();
	auto const viewport=application.GetGameViewport();
	auto const hudFocused=_hud.IsValid() && (_hud->HasAnyUserFocus() || _hud->HasFocusedDescendants());
	if ((!viewport.IsValid() || !viewport->HasAnyUserFocus()) && !hudFocused)
	{
		_heldKeys.Reset();
		_suppressedKeys.Reset();
		_f12Held=false;
	}
}

FString FGameplayInputProcessor::EngineCommand(FKeyEvent const& event) const
{
	// 전환 대상은 합의한 F1~F10 뱅크다. 이동·마우스와 별도 디버그 카메라 조작은 바꾸지 않는다.
	if (!IsFunctionBank(event.GetKey()))
	{
		return {};
	}
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (!FParse::Param(FCommandLine::Get(),TEXT("NoDebugExecBindings")))
	{
		for (int32 index=_originalDebugBindings.Num()-1;index>=0;--index)
		{
			auto const& binding=_originalDebugBindings[index];
			if (binding.Key==event.GetKey() && !binding.bDisabled && binding.Key!=EKeys::F11 && binding.Key!=EKeys::F12
				&& (!binding.Control || event.IsControlDown()) && (!binding.Shift || event.IsShiftDown())
				&& (!binding.Alt || event.IsAltDown()) && (!binding.Cmd || event.IsCommandDown())
				&& (!binding.bIgnoreCtrl || !event.IsControlDown()) && (!binding.bIgnoreShift || !event.IsShiftDown())
				&& (!binding.bIgnoreAlt || !event.IsAltDown()) && (!binding.bIgnoreCmd || !event.IsCommandDown()))
			{
				return binding.Command;
			}
		}
	}
#endif
	return {};
}

void FGameplayInputProcessor::ToggleMode(FSlateApplication& application)
{
	auto const bindings=_bindings.Pin();
	if (!bindings.IsValid() || !_controller.IsValid())
	{
		return;
	}
	auto const engineMode=!bindings->IsEngineMode();
	if (auto const viewport=_controller->GetWorld()->GetGameViewport(); IsValid(viewport))
	{
		if (engineMode)
		{
			_savedViewMode=viewport->ViewModeIndex;
		}
		else if (_savedViewMode!=INDEX_NONE)
		{
			viewport->SetViewMode(static_cast<EViewModeIndex>(_savedViewMode));
			_savedViewMode=INDEX_NONE;
		}
	}
	_suppressedKeys=_heldKeys;
	_controller->FlushPressedKeys();
	bindings->SetEngineMode(engineMode);
	if (TObjectPtr<UTestLevelHUDWidget> const hud=Cast<UTestLevelHUDWidget>(_hud.Get()); IsValid(hud))
	{
		hud->SetEngineInputMode(engineMode);
	}
	application.SetAllUserFocusToGameViewport(EFocusCause::SetDirectly);
	UE_LOG(LogTemp,Display,TEXT("입력 모드 전환: %s"),engineMode ? TEXT("언리얼") : TEXT("게임"));
}

bool FGameplayInputProcessor::HandleKeyDownEvent(FSlateApplication& application, FKeyEvent const& event)
{
	return RouteKey(application, event, true);
}

bool FGameplayInputProcessor::HandleKeyUpEvent(FSlateApplication& application, FKeyEvent const& event)
{
	return RouteKey(application, event, false);
}

bool FGameplayInputProcessor::RouteKey(FSlateApplication& application, FKeyEvent const& event, bool const pressed)
{
	auto const viewport = application.GetGameViewport();
	auto const hudFocused = _hud.IsValid() && (_hud->HasAnyUserFocus() || _hud->HasFocusedDescendants());
	if (!_controller.IsValid() || !viewport.IsValid() || (!viewport->HasAnyUserFocus() && !hudFocused))
	{
		return false;
	}
	CaptureDebugBindings();
	auto const key=event.GetKey();
	TObjectPtr<UTestLevelHUDWidget> const hud=Cast<UTestLevelHUDWidget>(_hud.Get());
	if (key==EKeys::F12)
	{
		auto const firstPress=pressed && !_f12Held && !event.IsRepeat();
		_f12Held=pressed;
		if (firstPress && !event.IsControlDown() && !event.IsAltDown() && !event.IsCommandDown() && !event.IsShiftDown()
			&& !GameplayInput::IsBlocked(*_controller) && !_controller->GetWorld()->IsPaused() && (!IsValid(hud) || !ModalOwnsInput(*hud)))
		{
			ToggleMode(application);
		}
		return true;
	}
	if (pressed)
	{
		_heldKeys.Add(key);
	}
	else
	{
		_heldKeys.Remove(key);
	}
	if (_suppressedKeys.Contains(key))
	{
		if (!pressed)
		{
			_suppressedKeys.Remove(key);
		}
		return true;
	}
	// 콘솔과 문자 편집의 일반 키는 넘기되 F키로 화면 모드가 바뀌지는 않게 한다.
	if (GameplayInput::IsBlocked(*_controller))
	{
		return IsFunctionBank(key);
	}
	if (IsValid(hud) && hud->HandleMapKey(key,pressed,event.IsRepeat()))
	{
		return true;
	}
	if (IsValid(hud) && (!IsEngineMode() || hud->IsInputHelpOpen() || hud->IsCharacterSelectionOpen()) && hud->HandleInputHelpKey(key, pressed, event.IsRepeat()))
	{
		return true;
	}
	if (IsEngineMode())
	{
		auto const command=EngineCommand(event);
		if (IsFunctionBank(key) || !command.IsEmpty())
		{
			if (pressed && !event.IsRepeat() && !command.IsEmpty() && (!IsValid(hud) || !ModalOwnsInput(*hud)))
			{
				_controller->ConsoleCommand(command,true);
			}
			return true;
		}
	}
	if (event.IsControlDown() || event.IsAltDown() || event.IsCommandDown())
	{
		return IsFunctionBank(key);
	}
	if (key == EKeys::Escape)
	{
		TObjectPtr<APawn> const pawn = _controller->GetPawn();
		TObjectPtr<UScreenshotModeComponent> const mode = IsValid(pawn) ? pawn->FindComponentByClass<UScreenshotModeComponent>() : nullptr;
		if (!IsValid(mode) || !mode->IsScreenshotActive())
		{
			return false;
		}
	}
	auto const bindings = _bindings.Pin();
	if (!bindings.IsValid() || !bindings->IsMappedKey(key))
	{
		return IsFunctionBank(key);
	}
	// HUD의 키 포커스를 통과시키되 액션 판정과 키 배치는 Enhanced Input에 맡긴다.
	_controller->InputKey(FInputKeyEventArgs(nullptr, INPUTDEVICEID_NONE, key,
		pressed ? (event.IsRepeat() ? IE_Repeat : IE_Pressed) : IE_Released,
		pressed ? 1.0F : 0.0F, false, FPlatformTime::Cycles64()));
	return true;
}
