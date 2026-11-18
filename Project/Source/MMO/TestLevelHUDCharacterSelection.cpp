#include "TestLevelHUDWidget.h"
#include "PlayerCharacterSelectionWidget.h"
#include "GraphicsSettingsWidget.h"
#include "TimeOfDaySettingsWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Framework/Application/SlateApplication.h"

bool UTestLevelHUDWidget::IsCharacterSelectionOpen() const
{
	return IsValid(_characterSelection) && _characterSelection->GetVisibility()!=ESlateVisibility::Collapsed;
}

void UTestLevelHUDWidget::ToggleCharacterSelection()
{
	if (IsScreenshotModeActive())
	{
		return;
	}
	auto const opening = !IsCharacterSelectionOpen();
	if (opening)
	{
		if (_cameraSettingsExpanded)
		{
			ToggleCameraSettings();
		}
		if (IsValid(_graphicsSettings) && _graphicsSettings->IsVisible())
		{
			ToggleGraphicsSettings();
		}
		if (IsValid(_todSettings) && _todSettings->IsVisible())
		{
			ToggleTODSettings();
		}
		if (IsWorldMapOpen())
		{
			ToggleWorldMap();
		}
		if (IsInputHelpOpen())
		{
			ToggleInputHelp();
		}
		_paused=false;
		UGameplayStatics::SetGamePaused(this,false);
		SetShown(TEXT("PopupLayer"),false);
		_portraitMenuOpen=false;
		_portraitChatOpen=false;
		if (_portraitApplied)
		{
			ApplyPortraitHud();
		}
		if (!IsValid(_characterSelection))
		{
			_characterSelection=CreateWidget<UPlayerCharacterSelectionWidget>(GetOwningPlayer());
			_characterSelection->_closeRequested.BindUObject(this,&UTestLevelHUDWidget::ToggleCharacterSelection);
			auto const slot=_root->AddChildToCanvas(_characterSelection);
			slot->SetAnchors(FAnchors(0,0,1,1));
			slot->SetOffsets(FMargin(0));
			slot->SetZOrder(550);
		}
		_characterSelection->SetVisibility(ESlateVisibility::Visible);
		_characterSelection->BeginSelection();
	}
	else
	{
		_characterSelection->EndSelection();
		_characterSelection->SetVisibility(ESlateVisibility::Collapsed);
	}
	ResetJoystick();
	GetOwningPlayer()->FlushPressedKeys();
	FInputModeGameAndUI input;
	input.SetHideCursorDuringCapture(false);
	input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	GetOwningPlayer()->SetInputMode(input);
	FSlateApplication::Get().SetAllUserFocusToGameViewport();
}
