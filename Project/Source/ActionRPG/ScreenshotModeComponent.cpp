#include "ScreenshotModeComponent.h"
#include "TestLevelHUDWidget.h"
#include "GameplayInputPolicy.h"
#include "Components/PrimitiveComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Framework/Application/SlateApplication.h"
#include "Slate/SGameLayerManager.h"
#include "UnrealClient.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/Guid.h"

UScreenshotModeComponent::UScreenshotModeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UScreenshotModeComponent::Initialize(UTestLevelHUDWidget& hud)
{
	_hud = &hud;
}

bool UScreenshotModeComponent::SetScreenshotActive(bool const active)
{
	if (_active == active)
	{
		return true;
	}
	if (!active && IsCapturing())
	{
		_exitAfterCapture = true;
		return true;
	}
	TObjectPtr<APawn> const pawn = Cast<APawn>(GetOwner());
	TObjectPtr<APlayerController> const controller = IsValid(pawn) ? Cast<APlayerController>(pawn->GetController()) : nullptr;
	TObjectPtr<UGameViewportClient> const viewport = GetWorld()->GetGameViewport();
	if (active)
	{
		if (!IsValid(controller) || !controller->IsLocalController() || !IsValid(viewport)
			|| !viewport->GetGameLayerManager().IsValid() || !FSlateApplication::IsInitialized()
			|| GameplayInput::IsBlocked(*controller))
		{
			return false;
		}
		if (_hud.IsValid())
		{
			_hud->PrepareScreenshotMode();
		}
		_previousFocus = FSlateApplication::Get().GetUserFocusedWidget(0);
		FSlateApplication::Get().DismissAllMenus();
		FSlateApplication::Get().ReleaseAllPointerCapture();
		_layer = viewport->GetGameLayerManager()->AsWidget();
		_previousVisibility = _layer.Pin()->GetVisibility();
		_layer.Pin()->SetVisibility(EVisibility::Hidden);
		_cursorShown = controller->bShowMouseCursor;
		_clickEvents = controller->bEnableClickEvents;
		_mouseOverEvents = controller->bEnableMouseOverEvents;
		controller->bShowMouseCursor = false;
		controller->bEnableClickEvents = false;
		controller->bEnableMouseOverEvents = false;
		_previousHud = controller->GetHUD();
		if (_previousHud.IsValid())
		{
			_hudShown = _previousHud->bShowHUD;
			_previousHud->bShowHUD = false;
		}
		_screenMessages = GAreScreenMessagesEnabled;
		GAreScreenMessagesEnabled = false;
		controller->FlushPressedKeys();
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
		_active = true;
		_lastResult.Reset();
		_spawnHandle = GetWorld()->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateWeakLambda(this,
			[this](TObjectPtr<AActor> const actor)
			{
				RegisterVisualActor(actor);
			}));
		for (TActorIterator<AActor> actor(GetWorld()); actor; ++actor)
		{
			RegisterVisualActor(*actor);
		}
		UE_LOG(LogTemp, Display, TEXT("스크린샷 모드: F7 촬영 · F10 또는 Esc 복귀"));
	}
	else
	{
		_active = false;
		_exitAfterCapture = false;
		GetWorld()->RemoveOnActorSpawnedHandler(_spawnHandle);
		_spawnHandle.Reset();
		for (auto const& entry : _hiddenVisuals)
		{
			if (entry.Key.IsValid())
			{
				entry.Key->SetHiddenInGame(entry.Value);
			}
		}
		_hiddenVisuals.Reset();
		if (auto const layer = _layer.Pin(); layer.IsValid())
		{
			layer->SetVisibility(_previousVisibility);
		}
		if (_previousHud.IsValid())
		{
			_previousHud->bShowHUD = _hudShown;
		}
		GAreScreenMessagesEnabled = _screenMessages;
		if (IsValid(controller))
		{
			controller->bShowMouseCursor = _cursorShown;
			controller->bEnableClickEvents = _clickEvents;
			controller->bEnableMouseOverEvents = _mouseOverEvents;
			controller->FlushPressedKeys();
		}
		if (FSlateApplication::IsInitialized())
		{
			auto const focus = _previousFocus.Pin();
			auto visible = focus.IsValid();
			auto ancestor = focus;
			while (ancestor.IsValid() && visible)
			{
				visible &= ancestor->GetVisibility().IsVisible();
				ancestor = ancestor->GetParentWidget();
			}
			if (visible)
			{
				FSlateApplication::Get().SetUserFocus(0, focus);
			}
		}
		if (!_lastResult.IsEmpty())
		{
			if (_hud.IsValid())
			{
				_hud->ShowScreenshotNotice(_lastResult);
			}
		}
	}
	return true;
}

void UScreenshotModeComponent::RegisterVisualActor(TObjectPtr<AActor> const actor)
{
	if (!_active || !IsValid(actor))
	{
		return;
	}
	TArray<TObjectPtr<UPrimitiveComponent>> components;
	actor->GetComponents(components);
	for (auto const component : components)
	{
		if ((component->IsA<UWidgetComponent>() || component->ComponentHasTag(TEXT("ScreenshotUI")))
			&& !_hiddenVisuals.Contains(component))
		{
			_hiddenVisuals.Add(component, component->bHiddenInGame);
			component->SetHiddenInGame(true);
		}
	}
}

bool UScreenshotModeComponent::RequestCapture()
{
	TObjectPtr<APawn> const pawn = Cast<APawn>(GetOwner());
	TObjectPtr<APlayerController> const controller = IsValid(pawn) ? Cast<APlayerController>(pawn->GetController()) : nullptr;
	if (!IsValid(controller) || GameplayInput::IsBlocked(*controller))
	{
		return false;
	}
	if (!_active || IsCapturing() || FPlatformTime::Seconds() - _lastRequest < 1
		|| FScreenshotRequest::IsScreenshotRequested())
	{
		return false;
	}
	_lastRequest = FPlatformTime::Seconds();
	_captureFrame = GFrameCounter + 2;
	_captureQueued = true;
	return true;
}

void UScreenshotModeComponent::CaptureProcessed()
{
	if (!_capturePending)
	{
		return;
	}
	_capturePending = false;
	FScreenshotRequest::OnScreenshotRequestProcessed().Remove(_processedHandle);
	_processedHandle.Reset();
	auto const saved = IFileManager::Get().FileSize(*_lastCapturePath) > 0;
	_lastResult = saved ? TEXT("스크린샷 저장: ") + _lastCapturePath : TEXT("스크린샷 저장 실패: 저장 폴더의 쓰기 권한을 확인해 주세요.");
	UE_LOG(LogTemp, Display, TEXT("%s"), *_lastResult);
}

void UScreenshotModeComponent::Update()
{
	if (!_active)
	{
		return;
	}
	TObjectPtr<APawn> const pawn = Cast<APawn>(GetOwner());
	TObjectPtr<APlayerController> const controller = IsValid(pawn) ? Cast<APlayerController>(pawn->GetController()) : nullptr;
	if (IsValid(controller) && GameplayInput::IsConsoleOpen(*controller))
	{
		// 콘솔 문구가 촬영 화면에 섞이지 않도록 아직 처리하지 않은 요청만 취소한다.
		if (IsCapturing())
		{
			_captureQueued = false;
			if (_capturePending && FScreenshotRequest::GetFilename() == _lastCapturePath)
			{
				FScreenshotRequest::Reset();
			}
			_capturePending = false;
			FScreenshotRequest::OnScreenshotRequestProcessed().Remove(_processedHandle);
			_processedHandle.Reset();
			_lastResult = TEXT("콘솔이 열려 촬영을 취소했습니다.");
		}
		SetScreenshotActive(false);
		return;
	}
	if (_exitAfterCapture && !IsCapturing())
	{
		SetScreenshotActive(false);
		return;
	}
	if (_captureQueued && FPlatformTime::Seconds() - _lastRequest > 10)
	{
		_captureQueued = false;
		_lastResult = TEXT("촬영 대기 시간이 초과되었습니다. 창 상태를 확인해 주세요.");
	}
	if (_captureQueued && GFrameCounter >= _captureFrame && !FScreenshotRequest::IsScreenshotRequested())
	{
		_captureQueued = false;
		auto const folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Screenshots/Clean"));
		IFileManager::Get().MakeDirectory(*folder, true);
		_lastCapturePath = folder / (FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S_")) + FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8) + TEXT(".png"));
		_capturePending = true;
		_captureStarted = FPlatformTime::Seconds();
		_processedHandle = FScreenshotRequest::OnScreenshotRequestProcessed().AddUObject(this, &UScreenshotModeComponent::CaptureProcessed);
		FScreenshotRequest::RequestScreenshot(_lastCapturePath, false, false, false, FIntRect(), true);
	}
	if (_capturePending && FPlatformTime::Seconds() - _captureStarted > 10)
	{
		if (FScreenshotRequest::GetFilename() == _lastCapturePath)
		{
			FScreenshotRequest::Reset();
		}
		CaptureProcessed();
	}
}

void UScreenshotModeComponent::EndPlay(EEndPlayReason::Type const reason)
{
	_captureQueued = false;
	if (_capturePending && FScreenshotRequest::GetFilename() == _lastCapturePath)
	{
		FScreenshotRequest::Reset();
	}
	_capturePending = false;
	FScreenshotRequest::OnScreenshotRequestProcessed().Remove(_processedHandle);
	_lastResult.Reset();
	SetScreenshotActive(false);
	Super::EndPlay(reason);
}
