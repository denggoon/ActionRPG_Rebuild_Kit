#pragma once

#include "Engine/Console.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWidget.h"

namespace GameplayInput
{
	inline bool IsEditingText()
	{
		if (!FSlateApplication::IsInitialized())
		{
			return false;
		}
		auto focused = FSlateApplication::Get().GetUserFocusedWidget(0);
		while (focused.IsValid())
		{
			auto const type = focused->GetTypeAsString();
			if (type.Contains(TEXT("EditableText")) || type.StartsWith(TEXT("SSpinBox")))
			{
				return true;
			}
			focused = focused->GetParentWidget();
		}
		return false;
	}
	inline bool IsConsoleOpen(APlayerController const& controller)
	{
		TObjectPtr<UWorld> const world = controller.GetWorld();
		TObjectPtr<UGameViewportClient> const viewport = IsValid(world) ? world->GetGameViewport() : nullptr;
		return IsValid(viewport) && IsValid(viewport->ViewportConsole) && viewport->ViewportConsole->ConsoleActive();
	}

	inline bool IsBlocked(APlayerController const& controller)
	{
		return IsConsoleOpen(controller) || IsEditingText();
	}
}
