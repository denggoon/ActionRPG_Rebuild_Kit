#include "ScreenshotModeVerificationComponent.h"
#include "ScreenshotModeComponent.h"
#include "TestLevelCharacter.h"
#include "TestLevelHUDWidget.h"
#include "CameraSettingsWidget.h"
#include "GraphicsSettingsWidget.h"
#include "TrainingDummyActor.h"
#include "GameplayInputPolicy.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "Engine/Console.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Framework/Application/SlateApplication.h"
#include "Slate/SGameLayerManager.h"
#include "Blueprint/WidgetTree.h"
#include "UnrealClient.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Widgets/Input/SEditableText.h"

void UScreenshotModeVerificationComponent::BeginPlay()
{
	Super::BeginPlay();
	GetWorld()->GetTimerManager().SetTimer(_timer, this, &UScreenshotModeVerificationComponent::Step, .35F, true, 3);
}

void UScreenshotModeVerificationComponent::Record(bool const passed, FString const& label)
{
	_passed &= passed;
	auto const result = MakeShared<FJsonObject>();
	result->SetStringField(TEXT("label"), label);
	result->SetBoolField(TEXT("passed"), passed);
	_results.Add(MakeShared<FJsonValueObject>(result));
	UE_LOG(LogTemp, Display, TEXT("스크린샷 모드 검사: %s · %s"), *label, passed ? TEXT("통과") : TEXT("실패"));
}

void UScreenshotModeVerificationComponent::Key(FKey const key, bool const pressed)
{
	auto const event = FKeyEvent(key, FModifierKeysState(), 0, false, 0, 0);
	if (pressed)
	{
		FSlateApplication::Get().ProcessKeyDownEvent(event);
	}
	else
	{
		FSlateApplication::Get().ProcessKeyUpEvent(event);
	}
}

void UScreenshotModeVerificationComponent::Step()
{
	TObjectPtr<ATestLevelCharacter> const character = CastChecked<ATestLevelCharacter>(GetOwner());
	TObjectPtr<APlayerController> const controller = CastChecked<APlayerController>(character->GetController());
	auto const viewport = GetWorld()->GetGameViewport();
	auto const directory = FPaths::ProjectSavedDir() / TEXT("ScreenshotModeVerification");
	if (_step == 0)
	{
		_mode = character->FindComponentByClass<UScreenshotModeComponent>();
		for (TObjectPtr<UTestLevelHUDWidget> const widget : TObjectRange<UTestLevelHUDWidget>())
		{
			if (widget->GetWorld() == GetWorld() && widget->IsInViewport())
			{
				_hud = widget;
				break;
			}
		}
		Record(_mode.IsValid() && _hud.IsValid() && !_mode->IsScreenshotActive(), TEXT("시작 상태는 일반 모드"));
		if (!_mode.IsValid() || !_hud.IsValid())
		{
			FPlatformMisc::RequestExitWithStatus(false, 1);
			return;
		}
		Record(!_mode->RequestCapture(), TEXT("일반 모드에서 전용 촬영 요청 거부"));
		_location = character->GetActorLocation();
		_cursorShown = controller->bShowMouseCursor;
		IFileManager::Get().MakeDirectory(*directory, true);
		FScreenshotRequest::RequestScreenshot(directory / TEXT("Before.png"), true, false);
	}
	else if (_step == 1)
	{
		_hud->ToggleGraphicsSettings();
		Key(EKeys::F10, true);
	}
	else if (_step == 2)
	{
		Key(EKeys::F10, false);
		Record(_mode->IsScreenshotActive(), TEXT("실제 F10 매핑으로 모드 진입"));
		Record(viewport->GetGameLayerManager()->AsWidget()->GetVisibility() == EVisibility::Hidden,
			TEXT("HUD·설정 패널·공간 이름표의 공통 표시 계층 숨김"));
		Record(_hud->_graphicsSettings->GetVisibility() != ESlateVisibility::Collapsed, TEXT("열린 설정 패널의 상태 보존"));
		Record(!_hud->BlocksWorldAttack() && !_hud->BlocksCameraInput(), TEXT("숨겨진 패널이 이동·카메라 입력을 막지 않음"));
		Record(!controller->bShowMouseCursor && !GAreScreenMessagesEnabled, TEXT("커서와 화면 디버그 문구 숨김"));
		Record(!GetWorld()->IsPaused(), TEXT("게임 진행을 일시정지하지 않음"));
		_spawned = GetWorld()->SpawnActor<ATrainingDummyActor>(character->GetActorLocation() + FVector(180, 0, 0), FRotator::ZeroRotator);
		Record(_spawned->FindComponentByClass<UWidgetComponent>()->bHiddenInGame, TEXT("모드 중 생성된 공간 UI도 숨김"));
		_lateWidget = CreateWidget<UCameraSettingsWidget>(controller);
		_lateWidget->AddToViewport(100);
		Record(viewport->GetGameLayerManager()->AsWidget()->GetVisibility() == EVisibility::Hidden, TEXT("모드 중 추가된 화면 UI도 숨김 계층 안에 유지"));
		_started = GetWorld()->GetTimeSeconds();
		Key(EKeys::W, true);
	}
	else if (_step == 3)
	{
		Key(EKeys::W, false);
		Record(FVector::Dist2D(character->GetActorLocation(), _location) > 1, TEXT("UI 없이 기존 이동 입력 유지"));
		Record(GetWorld()->GetTimeSeconds() > _started + .1, TEXT("모드 중 월드 시간 계속 진행"));
		Key(EKeys::F7, true);
	}
	else if (_step == 4)
	{
		Key(EKeys::F7, false);
		_firstPath = _mode->GetLastCapturePath();
		Record(!_firstPath.IsEmpty() && IFileManager::Get().FileSize(*_firstPath) > 1000,
			TEXT("실제 F7 매핑으로 UI 없는 PNG 저장"));
		Record(viewport->GetGameLayerManager()->AsWidget()->GetVisibility() == EVisibility::Hidden,
			TEXT("촬영 결과 안내가 모드 중 화면에 나타나지 않음"));
		Key(EKeys::Escape, true);
	}
	else if (_step == 5)
	{
		Key(EKeys::Escape, false);
		Record(!_mode->IsScreenshotActive() && viewport->GetGameLayerManager()->AsWidget()->GetVisibility().IsVisible(),
			TEXT("실제 Esc 입력으로 UI 복귀"));
		Record(controller->bShowMouseCursor == _cursorShown, TEXT("원래 커서 상태 복구"));
		Record(_hud->_graphicsSettings->GetVisibility() != ESlateVisibility::Collapsed, TEXT("복귀 후 기존 설정 패널 유지"));
		Record(!_spawned->FindComponentByClass<UWidgetComponent>()->bHiddenInGame, TEXT("공간 UI의 이전 숨김 상태 복구"));
		_lateWidget->RemoveFromParent();
		_hud->ToggleGraphicsSettings();
		_spawned->Destroy();
		FScreenshotRequest::RequestScreenshot(directory / TEXT("Restored.png"), true, false);
	}
	else if (_step == 6)
	{
		_hud->ExecuteAction(TEXT("TogglePause"), TEXT(""), 0);
		_hud->StartScreenshotMode();
		Record(_mode->IsScreenshotActive() && !GetWorld()->IsPaused(), TEXT("메뉴의 촬영 모드 버튼으로 일시정지 해제 후 진입"));
		Record(_mode->RequestCapture() && !_mode->RequestCapture(), TEXT("촬영 중 중복 요청 제한"));
		_mode->SetScreenshotActive(false);
	}
	else if (_step == 7)
	{
		Record(!_mode->IsScreenshotActive() && !_mode->IsCapturing(), TEXT("촬영 중 복귀 요청은 저장 후 안전하게 처리"));
		Record(_firstPath != _mode->GetLastCapturePath() && IFileManager::Get().FileSize(*_mode->GetLastCapturePath()) > 1000,
			TEXT("두 번째 촬영도 별도 파일로 저장"));
		_mode->SetScreenshotActive(true);
		viewport->ViewportConsole->FakeGotoState(TEXT("Typing"));
	}
	else if (_step == 8)
	{
		Record(!_mode->IsScreenshotActive() && !_mode->IsCapturing(), TEXT("콘솔을 열면 대기 촬영을 취소하고 숨김 모드에서 복귀"));
		Record(!_mode->SetScreenshotActive(true), TEXT("콘솔 입력 중에는 모드 진입 차단"));
		viewport->ViewportConsole->FakeGotoState(NAME_None);
		TSharedRef<SEditableText> const editor = SNew(SEditableText);
		viewport->AddViewportWidgetContent(editor);
		FSlateApplication::Get().SetUserFocus(0, editor);
		Record(!_mode->SetScreenshotActive(true), TEXT("텍스트 편집 중 모드 진입 차단"));
		viewport->RemoveViewportWidgetContent(editor);
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
	else if (_step == 9)
	{
		_mode->SetScreenshotActive(true);
		Record(_mode->RequestCapture(), TEXT("콘솔 전환 직전의 촬영 요청 대기"));
		viewport->ViewportConsole->FakeGotoState(TEXT("Typing"));
		_mode->Update();
		Record(!_mode->IsScreenshotActive() && !_mode->IsCapturing(), TEXT("콘솔이 열리면 아직 렌더링하지 않은 자체 촬영 취소"));
		viewport->ViewportConsole->FakeGotoState(NAME_None);

		TObjectPtr<UScreenshotModeComponent> const transientMode = NewObject<UScreenshotModeComponent>(character);
		character->AddInstanceComponent(transientMode);
		transientMode->RegisterComponent();
		transientMode->Initialize(*_hud.Get());
		transientMode->SetScreenshotActive(true);
		transientMode->DestroyComponent();
		Record(viewport->GetGameLayerManager()->AsWidget()->GetVisibility().IsVisible() && controller->bShowMouseCursor == _cursorShown,
			TEXT("컴포넌트 종료 시 UI·커서 복구"));
		_mode->SetScreenshotActive(false);
		character->SetActorLocation(_location);
		IFileManager::Get().Copy(*(directory / TEXT("Clean.png")), *_firstPath);
		auto const report = MakeShared<FJsonObject>();
		report->SetBoolField(TEXT("passed"), _passed);
		report->SetNumberField(TEXT("checks"), _results.Num());
		report->SetArrayField(TEXT("results"), _results);
		report->SetStringField(TEXT("capture"), _firstPath);
		int32 width = 0;
		int32 height = 0;
		controller->GetViewportSize(width, height);
		report->SetNumberField(TEXT("width"), width);
		report->SetNumberField(TEXT("height"), height);
		FString json;
		FJsonSerializer::Serialize(report, TJsonWriterFactory<>::Create(&json));
		FFileHelper::SaveStringToFile(json, *(FPaths::ProjectSavedDir() / TEXT("ScreenshotModeVerification.json")));
		GetWorld()->GetTimerManager().ClearTimer(_timer);
		FPlatformMisc::RequestExitWithStatus(false, _passed ? 0 : 1);
	}
	++_step;
}
