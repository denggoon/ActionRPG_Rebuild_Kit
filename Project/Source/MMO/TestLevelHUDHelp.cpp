#include "TestLevelHUDWidget.h"
#include "InputHelpWidget.h"
#include "TimerManager.h"
#include "GameplayInputPolicy.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/CanvasPanel.h"
#include "Components/TextBlock.h"
#include "Engine/Font.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "GraphicsSettingsWidget.h"
#include "TimeOfDaySettingsWidget.h"
#include "TestLevelCharacter.h"
#include "Engine/Console.h"
#include "Engine/GameViewportClient.h"
#include "GenericPlatform/GenericApplication.h"
#include "Widgets/SWindow.h"
#include "Widgets/Input/SEditableText.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "UnrealClient.h"

void UTestLevelHUDWidget::InitializeInputHelp()
{
	if (!IsValid(GetOwningPlayer()))
	{
		return;
	}
	_inputHelp = CreateWidget<UInputHelpWidget>(GetOwningPlayer());
	_inputHelp->_closeRequested.BindUObject(this, &UTestLevelHUDWidget::ToggleInputHelp);
	TObjectPtr<UCanvasPanelSlot> const helpSlot = _root->AddChildToCanvas(_inputHelp);
	helpSlot->SetAnchors(FAnchors(0, 0, 1, 1));
	helpSlot->SetOffsets(FMargin(0));
	helpSlot->SetZOrder(500);
	_inputHelp->SetVisibility(ESlateVisibility::Collapsed);
	_inputHelpEntry = WidgetTree->ConstructWidget<UTestLevelHUDButton>(UTestLevelHUDButton::StaticClass(), TEXT("InputHelpEntry"));
	FButtonStyle style;
	style.Normal = FSlateRoundedBoxBrush(FLinearColor(.012F, .024F, .043F), 8, FLinearColor(.9F, .66F, .19F), 1.2F);
	style.Hovered = FSlateRoundedBoxBrush(FLinearColor(.075F, .105F, .14F), 8, FLinearColor(.9F, .66F, .19F), 1.5F);
	style.Pressed = style.Hovered;
	_inputHelpEntry->SetStyle(style);
	TObjectPtr<UTextBlock> const label = WidgetTree->ConstructWidget<UTextBlock>();
	label->SetText(FText::FromString(TEXT("F1 도움말")));
	label->SetColorAndOpacity(FLinearColor(.96F, .86F, .62F));
	label->SetJustification(ETextJustify::Center);
	_inputHelpEntry->SetContent(label);
	_paths[TEXT("TopMenu")]->AddChildToCanvas(_inputHelpEntry);
	_inputHelpEntry->OnClicked.AddDynamic(this, &UTestLevelHUDWidget::ToggleInputHelp);
	UpdateInputHelpHud();
}

void UTestLevelHUDWidget::SetEngineInputMode(bool const engineMode)
{
	_engineInputMode=engineMode;
	if (IsValid(_inputHelpEntry))
	{
		if (TObjectPtr<UTextBlock> const label=Cast<UTextBlock>(_inputHelpEntry->GetContent()); IsValid(label))
		{
			label->SetText(FText::FromString(engineMode ? TEXT("조작 도움말") : TEXT("F1 도움말")));
		}
	}
	if (!IsValid(_inputModeBadge))
	{
		_inputModeBadge=WidgetTree->ConstructWidget<UBorder>();
		_inputModeBadge->SetBrush(FSlateRoundedBoxBrush(FLinearColor(.035F,.055F,.08F,.95F),6,FLinearColor(.9F,.66F,.19F),1));
		_inputModeBadge->SetBrushColor(FLinearColor::White);
		_inputModeBadge->SetPadding(FMargin(12,6));
		TObjectPtr<UTextBlock> const label=WidgetTree->ConstructWidget<UTextBlock>();
		label->SetFont(FSlateFontInfo(LoadObject<UFont>(nullptr,TEXT("/Game/UI/Fonts/F_NanumGothic.F_NanumGothic")),15));
		label->SetText(FText::FromString(TEXT("언리얼 입력 모드")));
		label->SetColorAndOpacity(FLinearColor(.98F,.8F,.36F));
		label->SetJustification(ETextJustify::Center);
		_inputModeBadge->SetContent(label);
		auto const slot=_root->AddChildToCanvas(_inputModeBadge);
		slot->SetAnchors(FAnchors(.5F,0));
		slot->SetAlignment(FVector2D(.5F,0));
		slot->SetPosition(FVector2D(0,190));
		slot->SetSize(FVector2D(260,38));
		slot->SetZOrder(55);
	}
	_inputModeBadge->SetVisibility(engineMode ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	ShowScreenshotNotice(engineMode ? TEXT("언리얼 입력 모드로 전환했습니다.") : TEXT("게임 입력 모드로 복귀했습니다."));
	_screenshotNoticeTime=3;
}

bool UTestLevelHUDWidget::IsEngineInputBadgeVisible() const
{
	return IsValid(_inputModeBadge) && _inputModeBadge->GetVisibility()==ESlateVisibility::HitTestInvisible;
}

bool UTestLevelHUDWidget::IsInputHelpOpen() const
{
	return IsValid(_inputHelp) && _inputHelp->GetVisibility() != ESlateVisibility::Collapsed;
}

void UTestLevelHUDWidget::ToggleInputHelp()
{
	if (!IsValid(_inputHelp) || IsScreenshotModeActive() || GameplayInput::IsConsoleOpen(*GetOwningPlayer()) || GameplayInput::IsEditingText())
	{
		return;
	}
	auto const opening = !IsInputHelpOpen();
	if (opening)
	{
		_inputHelp->RefreshBindings();
		_inputHelp->SelectTab(0);
	}
	_inputHelp->SetVisibility(opening ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	ResetJoystick();
	GetOwningPlayer()->FlushPressedKeys();
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetAllUserFocusToGameViewport(EFocusCause::SetDirectly);
	}
	UpdateInputHelpHud();
}

bool UTestLevelHUDWidget::HandleInputHelpKey(FKey const key, bool const pressed, bool const repeat)
{
	if (IsCharacterSelectionOpen())
	{
		if (key==EKeys::Escape && pressed && !repeat)
		{
			ToggleCharacterSelection();
		}
		return true;
	}
	if (IsScreenshotModeActive())
	{
		return key == EKeys::F1;
	}
	if (key == EKeys::F1)
	{
		if (pressed && !repeat)
		{
			ToggleInputHelp();
		}
		return true;
	}
	if (IsInputHelpOpen())
	{
		if (key == EKeys::Escape && pressed && !repeat)
		{
			ToggleInputHelp();
		}
		// 도움말을 보는 동안 플레이 키가 이동·공격으로 전달되지 않게 한다.
		return true;
	}
	return false;
}

void UTestLevelHUDWidget::UpdateInputHelpHud()
{
	if (!IsValid(_inputHelpEntry))
	{
		return;
	}
	TObjectPtr<UCanvasPanelSlot> const slot = CastChecked<UCanvasPanelSlot>(_inputHelpEntry->Slot);
	constexpr float unit = 1080.0F / 390.0F;
	auto const position = _portraitApplied ? FVector2D(-48 * unit, 45 * unit) : FVector2D(-290, 7);
	auto const size = _portraitApplied ? FVector2D(86 * unit, 22 * unit) : FVector2D(190, 54);
	if (!slot->GetPosition().Equals(position) || !slot->GetSize().Equals(size))
	{
		slot->SetAnchors(FAnchors(0, 0));
		slot->SetAlignment(FVector2D::ZeroVector);
		slot->SetPosition(position);
		slot->SetSize(size);
		slot->SetZOrder(50);
	}
	TObjectPtr<UTextBlock> const label = CastChecked<UTextBlock>(_inputHelpEntry->GetContent());
	auto const fontSize = _portraitApplied ? 22 : 16;
	if (label->GetFont().Size != fontSize)
	{
		TObjectPtr<UFont> const font = LoadObject<UFont>(nullptr, TEXT("/Game/UI/Fonts/F_NanumGothic.F_NanumGothic"));
		label->SetFont(FSlateFontInfo(font, fontSize));
	}
	auto const settingsOpen = _cameraSettingsExpanded || (IsValid(_graphicsSettings) && _graphicsSettings->GetVisibility() != ESlateVisibility::Collapsed)
		|| (IsValid(_todSettings) && _todSettings->GetVisibility() != ESlateVisibility::Collapsed);
	_inputHelpEntry->SetVisibility(IsInputHelpOpen() || settingsOpen || (_portraitApplied && _portraitMenuOpen) ? ESlateVisibility::Hidden : ESlateVisibility::Visible);
	_targetHint->SetVisibility(ESlateVisibility::Collapsed);
	SetShown(TEXT("CombatControls/AttackPreview/Hint"), false);
	SetLabel(TEXT("CombatControls/Jump/Label"), TEXT("점프"));
	for (int32 index = 0; index < 5; ++index)
	{
		SetShown(FString::Printf(TEXT("CombatControls/Skill%d/Keycap"), index), false);
		SetShown(FString::Printf(TEXT("ItemBar/Slot%d/Hotkey"), index + 1), false);
	}
	for (int32 index = 0; index < 2; ++index)
	{
		TObjectPtr<UTextBlock> const target = Cast<UTextBlock>(_targetButtons[index]->GetContent());
		if (IsValid(target))
		{
			auto const caption = FText::FromString(index == 0 ? TEXT("주목") : TEXT("다음"));
			if (!target->GetText().EqualTo(caption))
			{
				target->SetText(caption);
			}
		}
	}
}

void UTestLevelHUDWidget::VerifyInputHelp(float const deltaSeconds)
{
#if !UE_BUILD_SHIPPING
	_inputHelpCheckTime += GetWorld()->IsPaused() ? FSlateApplication::Get().GetDeltaTime() : deltaSeconds;
	if (_inputHelpCheckTime < 2 || !IsValid(_inputHelp))
	{
		return;
	}
	_inputHelpCheckTime = 0;
	auto const record = [this](bool const passed, FString const& label)
	{
		auto const item = MakeShared<FJsonObject>();
		item->SetBoolField(TEXT("passed"), passed);
		item->SetStringField(TEXT("label"), label);
		_inputHelpChecks.Add(MakeShared<FJsonValueObject>(item));
	};
	auto const key = [](FKey const value, bool const pressed, bool const repeat = false)
	{
		auto const event = FKeyEvent(value, FModifierKeysState(), 0, repeat, 0, 0);
		if (pressed)
		{
			FSlateApplication::Get().ProcessKeyDownEvent(event);
		}
		else
		{
			FSlateApplication::Get().ProcessKeyUpEvent(event);
		}
	};
	auto const tap = [&key](FKey const value)
	{
		key(value, true);
		key(value, false);
	};
	auto const click = [this](FVector2D const local)
	{
		auto const absolute = _inputHelp->GetCachedGeometry().LocalToAbsolute(local);
		auto const event = FPointerEvent(FSlateApplication::CursorPointerIndex, absolute, absolute, TSet<FKey>{EKeys::LeftMouseButton}, EKeys::LeftMouseButton, 0, FModifierKeysState());
		return _inputHelp->NativeOnMouseButtonDown(_inputHelp->GetCachedGeometry(), event).IsEventHandled();
	};
	auto const capture = [](FString const& name)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("InputHelpVerification") / (name + TEXT(".png")), true, false);
	};
	auto const separated = [&record, this]()
	{
		auto const bounds = [](UWidget const& widget)
		{
			auto const& geometry = widget.GetCachedGeometry();
			auto const start = geometry.LocalToAbsolute(FVector2D::ZeroVector);
			auto const end = geometry.LocalToAbsolute(geometry.GetLocalSize());
			return FSlateRect(start.X, start.Y, end.X, end.Y);
		};
		auto const a = bounds(*_inputHelpEntry);
		for (auto const& path : {TEXT("Minimap/CameraPreview"), TEXT("TopMenu/Menu_3")})
		{
			auto const b = bounds(*_paths[path]);
			record(!(a.Left < b.Right && a.Right > b.Left && a.Top < b.Bottom && a.Bottom > b.Top), FString(path) + TEXT(" 도움말 버튼과 겹치지 않음"));
		}
		record(_inputHelpEntry->IsVisible(), TEXT("도움말 진입 버튼 표시"));
		record(_targetHint->GetVisibility() == ESlateVisibility::Collapsed, TEXT("상단 상시 키 안내 숨김"));
		for (int32 index = 0; index < 5; ++index)
		{
			record(_paths[FString::Printf(TEXT("CombatControls/Skill%d/Keycap"), index)]->GetVisibility() == ESlateVisibility::Collapsed, FString::Printf(TEXT("스킬 %d 키 안내 숨김"), index));
			record(_paths[FString::Printf(TEXT("ItemBar/Slot%d/Hotkey"), index + 1)]->GetVisibility() == ESlateVisibility::Collapsed, FString::Printf(TEXT("아이템 %d 키 안내 숨김"), index + 1));
		}
	};
	auto const pauseLayout = [&record, this]()
	{
		auto const bounds = [](UWidget const& widget)
		{
			auto const& geometry = widget.GetCachedGeometry();
			auto const start = geometry.LocalToAbsolute(FVector2D::ZeroVector);
			auto const end = geometry.LocalToAbsolute(geometry.GetLocalSize());
			return FSlateRect(start.X, start.Y, end.X, end.Y);
		};
		auto const body = bounds(*_paths[TEXT("PopupLayer/Dialog/Body")]);
		auto const screenshot = bounds(*_screenshotMenuButton);
		auto const close = bounds(*_paths[TEXT("PopupLayer/Dialog/Close")]);
		record(body.Bottom + 4 <= screenshot.Top && screenshot.Bottom + 4 <= close.Top, TEXT("일시정지 안내·촬영 버튼·확인 버튼이 간격을 두고 분리됨"));
		record(FMath::IsNearlyEqual(screenshot.Left, close.Left, 1) && FMath::IsNearlyEqual(screenshot.Right, close.Right, 1), TEXT("일시정지 버튼의 좌우 정렬과 너비 일치"));
		record(GetWorld()->IsPaused(), TEXT("정리한 일시정지 화면에서 게임 정지 유지"));
		TObjectPtr<UTextBlock> const label = CastChecked<UTextBlock>(_screenshotMenuButton->GetContent());
		record(label->GetFont().Size == _labels[TEXT("PopupLayer/Dialog/Close/Label")]->GetFont().Size, TEXT("촬영·확인 버튼 글꼴 크기 일치"));
		if (_portraitApplied)
		{
			record(_paths[TEXT("PopupLayer")]->GetParent() == _portraitLayer->GetParent()
				&& CastChecked<UCanvasPanelSlot>(_paths[TEXT("PopupLayer")]->Slot)->GetZOrder() > CastChecked<UCanvasPanelSlot>(_portraitLayer->Slot)->GetZOrder(), TEXT("세로 팝업이 더보기·조작 버튼 위에 표시됨"));
		}
	};
	if (_inputHelpCheckStep == 0)
	{
		auto const window = GEngine->GameViewport->GetWindow();
		FDisplayMetrics metrics;
		FDisplayMetrics::RebuildDisplayMetrics(metrics);
		for (auto const& monitor : metrics.MonitorInfo)
		{
			if (monitor.bIsPrimary)
			{
				window->MoveWindowTo({double(monitor.WorkArea.Left + 100), double(monitor.WorkArea.Top + 100)});
			}
		}
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
	else if (_inputHelpCheckStep == 1)
	{
		ApplyDisplayMode(false, false);
	}
	else if (_inputHelpCheckStep == 2)
	{
		separated();
		TArray<TPair<FKey, FString>> const expected = {
			{EKeys::W, TEXT("MoveForward")}, {EKeys::A, TEXT("MoveLeft")}, {EKeys::S, TEXT("MoveBackward")}, {EKeys::D, TEXT("MoveRight")},
			{EKeys::Tab, TEXT("Target")}, {EKeys::Q, TEXT("PreviousTarget")}, {EKeys::E, TEXT("NextTarget")},
			{EKeys::SpaceBar, TEXT("JumpOrQuickStep")}, {EKeys::LeftShift, TEXT("Dodge")}, {EKeys::RightShift, TEXT("Dodge")},
			{EKeys::LeftMouseButton, TEXT("Attack")}, {EKeys::RightMouseButton, TEXT("Orbit")}, {EKeys::ThumbMouseButton2, TEXT("Guard")}, {EKeys::ThumbMouseButton, TEXT("Dodge")},
			{EKeys::MouseScrollUp, TEXT("ZoomIn")}, {EKeys::MouseScrollDown, TEXT("ZoomOut")},
			{EKeys::F1, TEXT("Help")}, {EKeys::F7, TEXT("ScreenshotCapture")}, {EKeys::F10, TEXT("ScreenshotMode")},
			{EKeys::F2, TEXT("Style")}, {EKeys::F3, TEXT("CameraPreset")}, {EKeys::R, TEXT("ResetPosition")}, {EKeys::One, TEXT("Idle1")}, {EKeys::Six, TEXT("Idle6")},
			{EKeys::F8, TEXT("ToggleOrientation")}
			,{EKeys::F5,TEXT("SeoyoonBody")},{EKeys::F6,TEXT("WithBody")}
		};
		for (auto const& item : expected)
		{
			record(_inputHelp->HasBinding(item.Key, item.Value), item.Key.GetFName().ToString() + TEXT(" 현재 키 설명") );
		}
		record(!_inputHelp->HasBinding(EKeys::One, TEXT("Attack")), TEXT("숫자 키를 스킬로 잘못 표시하지 않음"));
		capture(TEXT("LandscapeClean"));
		tap(EKeys::F1);
	}
	else if (_inputHelpCheckStep == 3)
	{
		record(IsInputHelpOpen() && _inputHelp->GetSelectedTab() == 0, TEXT("실제 F1 입력으로 기본 조작 도움말 열기"));
		record(BlocksWorldAttack() && BlocksCameraInput(), TEXT("도움말 전체 영역에서 월드 공격·카메라 차단"));
		_inputHelpCheckLocation = GetOwningPlayerPawn()->GetActorLocation();
		key(EKeys::F1, true, true);
		record(IsInputHelpOpen(), TEXT("F1 키 반복으로 도움말이 닫히지 않음"));
		key(EKeys::W, true);
		CastChecked<ATestLevelCharacter>(GetOwningPlayerPawn())->InjectInputForVerification(TEXT("LeftMouseButton"), true, 1);
	}
	else if (_inputHelpCheckStep == 4)
	{
		record(GetOwningPlayerPawn()->GetActorLocation().Equals(_inputHelpCheckLocation, .1), TEXT("도움말 중 이동·공격 입력으로 캐릭터가 이동하지 않음"));
		key(EKeys::W, false);
		CastChecked<ATestLevelCharacter>(GetOwningPlayerPawn())->InjectInputForVerification(TEXT("LeftMouseButton"), false, 0);
		capture(TEXT("LandscapeBasic"));
	}
	else if (_inputHelpCheckStep == 5)
	{
		record(click(_inputHelp->GetTabPosition(1)) && _inputHelp->GetSelectedTab() == 1, TEXT("화면·촬영 탭 클릭"));
	}
	else if (_inputHelpCheckStep == 6)
	{
		capture(TEXT("LandscapeCapture"));
	}
	else if (_inputHelpCheckStep == 7)
	{
		click(_inputHelp->GetTabPosition(2));
	}
	else if (_inputHelpCheckStep == 8)
	{
		record(_inputHelp->GetSelectedTab() == 2, TEXT("개발·테스트 탭 클릭"));
		capture(TEXT("LandscapeDevelopment"));
	}
	else if (_inputHelpCheckStep == 9)
	{
		tap(EKeys::Escape);
		record(!IsInputHelpOpen(), TEXT("Esc로 도움말 닫기"));
		_inputHelpEntry->OnClicked.Broadcast();
		record(IsInputHelpOpen(), TEXT("도움말 버튼으로 열기"));
	}
	else if (_inputHelpCheckStep == 10)
	{
		record(click(_inputHelp->GetClosePosition()) && !IsInputHelpOpen(), TEXT("우측 상단 닫기 클릭"));
		ApplyDisplayMode(true, false);
	}
	else if (_inputHelpCheckStep == 11)
	{
		separated();
		capture(TEXT("PortraitClean"));
	}
	else if (_inputHelpCheckStep == 12)
	{
		tap(EKeys::F1);
	}
	else if (_inputHelpCheckStep == 13)
	{
		record(IsInputHelpOpen(), TEXT("세로 화면에서도 F1 도움말 열기"));
		capture(TEXT("PortraitBasic"));
	}
	else if (_inputHelpCheckStep == 14)
	{
		click(_inputHelp->GetTabPosition(1));
	}
	else if (_inputHelpCheckStep == 15)
	{
		capture(TEXT("PortraitCapture"));
	}
	else if (_inputHelpCheckStep == 16)
	{
		click(_inputHelp->GetTabPosition(2));
	}
	else if (_inputHelpCheckStep == 17)
	{
		capture(TEXT("PortraitDevelopment"));
	}
	else if (_inputHelpCheckStep == 18)
	{
		tap(EKeys::F1);
		record(!IsInputHelpOpen(), TEXT("F1로 도움말 닫기"));
		ApplyDisplayMode(false, false);
	}
	else if (_inputHelpCheckStep == 19)
	{
		separated();
		ToggleGraphicsSettings();
	}
	else if (_inputHelpCheckStep == 20)
	{
		tap(EKeys::F1);
		record(IsInputHelpOpen() && _graphicsSettings->GetVisibility() != ESlateVisibility::Collapsed, TEXT("설정 패널을 보존한 채 도움말 열기"));
	}
	else if (_inputHelpCheckStep == 21)
	{
		tap(EKeys::Escape);
		ToggleGraphicsSettings();
		_inputHelpEditor = SNew(SEditableText);
		GetWorld()->GetGameViewport()->AddViewportWidgetContent(_inputHelpEditor.ToSharedRef(), 1000);
		FSlateApplication::Get().SetKeyboardFocus(_inputHelpEditor, EFocusCause::SetDirectly);
	}
	else if (_inputHelpCheckStep == 22)
	{
		tap(EKeys::F1);
		record(GameplayInput::IsEditingText() && !IsInputHelpOpen(), TEXT("텍스트 편집 중 F1이 도움말을 열지 않음"));
		GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(_inputHelpEditor.ToSharedRef());
		_inputHelpEditor.Reset();
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
		StartScreenshotMode();
		tap(EKeys::F1);
		record(!IsInputHelpOpen() && IsScreenshotModeActive(), TEXT("UI 없는 촬영 모드에서 F1 안내가 나타나지 않음"));
		// UI 계층을 숨기면 HUD 틱도 멈추므로 월드 타이머에서 복귀 입력을 보낸다.
		FTimerHandle timer;
		GetWorld()->GetTimerManager().SetTimer(timer, FTimerDelegate::CreateWeakLambda(this, []()
		{
			auto const event = FKeyEvent(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0);
			FSlateApplication::Get().ProcessKeyDownEvent(event);
			FSlateApplication::Get().ProcessKeyUpEvent(event);
		}), .5F, false);
	}
	else if (_inputHelpCheckStep == 23)
	{
		record(!IsScreenshotModeActive(), TEXT("도움말 추가 후에도 촬영 모드 Esc 복귀"));
		record(!GetWorld()->GetGameViewport()->EngineShowFlags.Wireframe, TEXT("F1이 엔진의 와이어프레임 표시를 켜지 않음"));
	}
	else if (_inputHelpCheckStep == 24)
	{
		key(EKeys::F8, true);
	}
	else if (_inputHelpCheckStep == 25)
	{
		record(_portraitApplied, TEXT("실제 F8 매핑으로 세로 모드 전환"));
		key(EKeys::F8, true, true);
	}
	else if (_inputHelpCheckStep == 26)
	{
		record(_portraitApplied, TEXT("F8 키 반복으로 화면 방향이 연속 변경되지 않음"));
		key(EKeys::F8, false);
	}
	else if (_inputHelpCheckStep == 27)
	{
		key(EKeys::F8, true);
	}
	else if (_inputHelpCheckStep == 28)
	{
		record(!_portraitApplied, TEXT("F8을 다시 눌러 가로 모드 복귀"));
		key(EKeys::F8, false);
		ExecuteAction(TEXT("TogglePause"), TEXT(""), 0);
	}
	else if (_inputHelpCheckStep == 29)
	{
		pauseLayout();
		capture(TEXT("LandscapePause"));
	}
	else if (_inputHelpCheckStep == 30)
	{
		ExecuteAction(TEXT("ClosePopup"), TEXT(""), 0);
		record(!GetWorld()->IsPaused(), TEXT("정리한 확인 버튼의 동작으로 게임 재개"));
		ApplyDisplayMode(true, false);
	}
	else if (_inputHelpCheckStep == 31)
	{
		ExecuteAction(TEXT("TogglePause"), TEXT(""), 0);
	}
	else if (_inputHelpCheckStep == 32)
	{
		pauseLayout();
		capture(TEXT("PortraitPause"));
	}
	else if (_inputHelpCheckStep == 33)
	{
		ExecuteAction(TEXT("ClosePopup"), TEXT(""), 0);
		ApplyDisplayMode(false, false);
	}
	else
	{
		auto const report = MakeShared<FJsonObject>();
		auto passed = true;
		for (auto const& item : _inputHelpChecks)
		{
			passed &= item->AsObject()->GetBoolField(TEXT("passed"));
		}
		report->SetBoolField(TEXT("passed"), passed);
		report->SetNumberField(TEXT("checks"), _inputHelpChecks.Num());
		report->SetArrayField(TEXT("results"), _inputHelpChecks);
		FString text;
		FJsonSerializer::Serialize(report, TJsonWriterFactory<>::Create(&text));
		FFileHelper::SaveStringToFile(text, *(FPaths::ProjectSavedDir() / TEXT("InputHelpVerification.json")));
		UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
	}
	++_inputHelpCheckStep;
#endif
}
