#include "InputModeVerificationComponent.h"
#include "TestLevelCharacter.h"
#include "MannequinAppearanceSubsystem.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "TestLevelHUDWidget.h"
#include "GameplayInputBindings.h"
#include "PlayerAppearanceComponent.h"
#include "GraphicsSettingsComponent.h"
#include "CameraSettingsWidget.h"
#include "CombatHealthComponent.h"
#include "IdleVariationComponent.h"
#include "ScreenshotModeComponent.h"
#include "InputHelpWidget.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Console.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Input/SEditableText.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

UInputModeVerificationComponent::UInputModeVerificationComponent()
{
	PrimaryComponentTick.bCanEverTick=false;
}

void UInputModeVerificationComponent::BeginPlay()
{
	Super::BeginPlay();
	_character=Cast<ATestLevelCharacter>(GetOwner());
	FTimerManagerTimerParameters parameters;
	parameters.bLoop=true;
	parameters.bMaxOncePerFrame=true;
	GetWorld()->GetTimerManager().SetTimer(_timer,this,&UInputModeVerificationComponent::Update,1.0F/60,parameters);
}

void UInputModeVerificationComponent::Key(FKey const key,bool const down,bool const repeat) const
{
	FKeyEvent const event(key,FModifierKeysState(),0,repeat,0,0);
	if (down)
	{
		FSlateApplication::Get().ProcessKeyDownEvent(event);
	}
	else
	{
		FSlateApplication::Get().ProcessKeyUpEvent(event);
	}
}

void UInputModeVerificationComponent::Tap(FKey const key) const
{
	Key(key,true);
	Key(key,false);
}

void UInputModeVerificationComponent::Check(FString const& name,bool const passed)
{
	_passed &= passed;
	_checks.Add(FString::Printf(TEXT("{\"name\":\"%s\",\"passed\":%s}"),*name,passed ? TEXT("true") : TEXT("false")));
	UE_LOG(LogTemp,Display,TEXT("INPUT_MODE_CHECK %s: %s"),passed ? TEXT("PASS") : TEXT("FAIL"),*name);
}

void UInputModeVerificationComponent::Capture(FString const& name) const
{
	FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("InputModeVerification")/(name+TEXT(".png")),true,false);
}

void UInputModeVerificationComponent::Finish()
{
	FFileHelper::SaveStringToFile(FString::Printf(TEXT("{\"passed\":%s,\"checks\":[%s]}"),_passed ? TEXT("true") : TEXT("false"),*FString::Join(_checks,TEXT(","))),*(FPaths::ProjectSavedDir()/TEXT("InputModeVerification.json")));
	UE_LOG(LogTemp,Display,TEXT("INPUT_MODE_VERIFICATION %s: %d"),_passed ? TEXT("PASS") : TEXT("FAIL"),_checks.Num());
	GetWorld()->GetTimerManager().ClearTimer(_timer);
	UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(),TEXT("quit"));
}

void UInputModeVerificationComponent::Update()
{
	_elapsed+=GetWorld()->GetDeltaSeconds();
	if (!_character.IsValid() || !IsValid(_character->_hudWidget))
	{
		return;
	}
	auto& character=*_character;
	character._idleVariation->NotifyActivity();
	auto const hud=character._hudWidget;
	auto const appearance=character._appearance;
	auto const controller=CastChecked<APlayerController>(character.GetController());
	auto const viewport=GetWorld()->GetGameViewport();
	auto const mode=[&] { return character._gameplayInput->IsEngineMode(); };
	auto const camera=[&] { return hud->_cameraSettings->GetPresetStatusLabel(); };
	auto const view=[&] { return viewport->ViewModeIndex; };
	auto const mannequin = MakeWeakObjectPtr(GetWorld()->GetSubsystem<UMannequinAppearanceSubsystem>());
	if (_elapsed>35)
	{
		Check(FString::Printf(TEXT("단계 %d 제한 시간"),_step),false);
		Finish();
		return;
	}
	if (_elapsed<.4F || (_step==0 && _elapsed<4))
	{
		return;
	}
	FString error;
	switch (_step)
	{
	case 0:
	{
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
		Check(TEXT("실행 기본값은 게임 입력"),!mode() && !hud->IsEngineInputMode() && !hud->IsEngineInputBadgeVisible());
		Check(TEXT("네이티브 F5 중복 실행 경로 차단"),controller->PlayerInput->GetBind(EKeys::F5).IsEmpty());
		_viewMode=view();
		auto const origin=character.GetActorLocation()+FVector(0,0,3000);
		auto const floor=GetWorld()->SpawnActor<AStaticMeshActor>(origin-FVector(0,0,50),FRotator::ZeroRotator);
		floor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		floor->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
		floor->SetActorScale3D(FVector(80,80,1));
		floor->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		character.SetActorLocation(origin+FVector(0,0,140),false,{},ETeleportType::TeleportPhysics);
		appearance->Prepare(1);
		break;
	}
	case 1:
	{
		if (appearance->IsLoading() || !appearance->CanChange(error))
		{
			return;
		}
		Check(TEXT("검수용 남성 적용"),appearance->ApplyPrepared(1,error,false));
		Key(EKeys::F5,true);
		break;
	}
	case 2:
	{
		if (appearance->IsLoading())
		{
			return;
		}
		Check(TEXT("게임 F5는 여성으로 전환"),appearance->GetSelectedIndex()==0);
		Check(TEXT("게임 F5는 화면 표시 모드를 바꾸지 않음"),view()==_viewMode);
		Key(EKeys::F5,false);
		Capture(TEXT("GameMode"));
		_style=character._graphicsSettings->GetSelectedPreset();
		Tap(EKeys::F2);
		break;
	}
	case 3:
	{
		Check(TEXT("게임 F2는 아트풍만 순환"),character._graphicsSettings->GetSelectedPreset()!=_style && view()==_viewMode);
		_camera=camera();
		Tap(EKeys::F3);
		break;
	}
	case 4:
	{
		Check(TEXT("게임 F3는 카메라만 순환"),camera()!=_camera && view()==_viewMode);
		Key(EKeys::F6,true);
		break;
	}
	case 5:
	{
		if (appearance->IsLoading())
		{
			return;
		}
		Check(TEXT("게임 F6는 남성 체형 전환"),appearance->GetSelectedIndex()==1);
		Key(EKeys::F6,false);
		_style=character._graphicsSettings->GetSelectedPreset();
		_camera=camera();
		_health=character._health->GetHealth();
		controller->GetViewportSize(_viewportSize.X,_viewportSize.Y);
		Key(EKeys::F12,true);
		break;
	}
	case 6:
	{
		Check(TEXT("F12로 언리얼 모드와 상태 표시 진입"),mode() && hud->IsEngineInputMode() && hud->IsEngineInputBadgeVisible());
		Key(EKeys::F12,true,true);
		Check(TEXT("F12 유지 반복으로 다시 전환하지 않음"),mode());
		Key(EKeys::F12,false);
		Tap(EKeys::F5);
		break;
	}
	case 7:
	{
		Check(TEXT("언리얼 F5는 셰이더 복잡도"),view()==VMI_ShaderComplexity);
		Check(TEXT("언리얼 F5는 캐릭터를 바꾸지 않음"),appearance->GetSelectedIndex()==1);
		Capture(TEXT("EngineShaderComplexity"));
		Tap(EKeys::F6);Tap(EKeys::F7);Tap(EKeys::F8);Tap(EKeys::F10);
		break;
	}
	case 8:
	{
		FIntPoint size;
		controller->GetViewportSize(size.X,size.Y);
		Check(TEXT("언리얼 F6는 남성 체형을 순환하지 않음"),appearance->GetSelectedIndex()==1);
		Check(TEXT("언리얼 F7 F8 F10 게임 기능 차단"),!character._screenshotMode->IsScreenshotActive() && size==_viewportSize);
		Tap(EKeys::F2);
		break;
	}
	case 9:
	{
		Check(TEXT("언리얼 F2는 무조명이며 아트풍 유지"),view()==VMI_Unlit && character._graphicsSettings->GetSelectedPreset()==_style);
		Tap(EKeys::F3);
		break;
	}
	case 10:
	{
		Check(TEXT("언리얼 F3는 조명이며 카메라 유지"),view()==VMI_Lit && camera()==_camera);
		Tap(EKeys::F1);
		break;
	}
	case 11:
	{
		Check(TEXT("언리얼 F1은 와이어프레임이며 도움말을 열지 않음"),view()==VMI_Wireframe && !hud->IsInputHelpOpen());
		Capture(TEXT("EngineWireframe"));
		Tap(EKeys::F4);
		break;
	}
	case 12:
	{
		Check(TEXT("언리얼 F4는 디테일 조명"),view()==VMI_Lit_DetailLighting);
		Check(TEXT("언리얼 F4는 마네킹을 켜지 않음"),mannequin.IsValid() && !mannequin->IsEnabled());
		Tap(EKeys::F9);
		Check(TEXT("언리얼 F9는 스크린샷 요청"),FScreenshotRequest::IsScreenshotRequested());
		break;
	}
	case 13:
	{
		Key(EKeys::W,true);
		break;
	}
	case 14:
	{
		Check(TEXT("언리얼 모드에서도 WASD 이동 유지"),character.GetVelocity().Size2D()>100);
		Key(EKeys::W,false);
		Key(EKeys::F5,true);
		Tap(EKeys::F12);
		break;
	}
	case 15:
	{
		Check(TEXT("F12로 게임 모드와 진입 전 화면 복원"),!mode() && view()==_viewMode && !hud->IsEngineInputBadgeVisible());
		Key(EKeys::F5,true,true);
		break;
	}
	case 16:
	{
		Check(TEXT("모드 변경 전 누른 F5는 놓기 전까지 재실행 차단"),appearance->GetSelectedIndex()==1);
		Key(EKeys::F5,false);
		Key(EKeys::F5,true);
		break;
	}
	case 17:
	{
		if (appearance->IsLoading())
		{
			return;
		}
		Check(TEXT("복귀 후 새 F5 입력은 체형만 변경"),appearance->GetSelectedIndex()==0 && view()==_viewMode);
		Key(EKeys::F5,false);
		Check(TEXT("모드 왕복에서 아트풍 카메라 체력 유지"),character._graphicsSettings->GetSelectedPreset()==_style && camera()==_camera && character._health->GetHealth()==_health);
		Capture(TEXT("GameRestored"));
		hud->ToggleCharacterSelection();
		Tap(EKeys::F12);
		break;
	}
	case 18:
	{
		Check(TEXT("캐릭터 패널에서 F12 차단"),!mode() && hud->IsCharacterSelectionOpen());
		hud->ToggleCharacterSelection();
		hud->ToggleInputHelp();
		Tap(EKeys::F12);
		break;
	}
	case 19:
	{
		Check(TEXT("도움말에서 F12 차단"),!mode() && hud->IsInputHelpOpen());
		hud->ToggleInputHelp();
		hud->ToggleCameraSettings();
		Tap(EKeys::F12);
		break;
	}
	case 20:
	{
		Check(TEXT("카메라 설정에서 F12 차단"),!mode() && hud->IsSettingsPanelOpen());
		hud->ToggleCameraSettings();
		_edit=SNew(SEditableText).Text(FText::FromString(TEXT("입력 확인")));
		viewport->AddViewportWidgetContent(_edit.ToSharedRef(),999);
		FSlateApplication::Get().SetKeyboardFocus(_edit);
		Tap(EKeys::F12);
		break;
	}
	case 21:
	{
		Check(TEXT("문자 입력 중 F12 차단"),!mode());
		viewport->RemoveViewportWidgetContent(_edit.ToSharedRef());
		_edit.Reset();
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
		viewport->ViewportConsole->FakeGotoState(TEXT("Typing"));
		Tap(EKeys::F12);Tap(EKeys::F5);
		break;
	}
	case 22:
	{
		Check(TEXT("콘솔 중 F12와 F5 화면 변경 차단"),!mode() && view()==_viewMode);
		viewport->ViewportConsole->FakeGotoState(NAME_None);
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
		character._screenshotMode->SetScreenshotActive(true);
		Tap(EKeys::F12);
		break;
	}
	case 23:
	{
		Check(TEXT("촬영 모드 중 F12 차단"),!mode() && character._screenshotMode->IsScreenshotActive());
		character._screenshotMode->SetScreenshotActive(false);
		UGameplayStatics::SetGamePaused(GetWorld(),true);
		Tap(EKeys::F12);
		Check(TEXT("일시정지 중 F12 차단"),!mode());
		UGameplayStatics::SetGamePaused(GetWorld(),false);
		_help=CreateWidget<UInputHelpWidget>(controller,UInputHelpWidget::StaticClass());
		_help->RefreshBindings();
		_help->SelectTab(2);
		_help->AddToViewport(1000);
		Check(TEXT("도움말에 F12 입력 모드 안내"),_help->HasBinding(EKeys::F12,TEXT("InputMode")));
		Check(TEXT("도움말에 F4 외형 전환 안내"),_help->HasBinding(EKeys::F4,TEXT("Mannequin")));
		break;
	}
	case 24:
	{
		Capture(TEXT("HelpInputModes"));
		break;
	}
	case 25:
	{
		_help->RemoveFromParent();
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
		Check(TEXT("게임 시작 외형은 원본"),mannequin.IsValid() && !mannequin->IsEnabled());
		_mannequinPose = character.GetMesh()->GetAnimInstance();
		Key(EKeys::F4,true);
		break;
	}
	case 26:
	{
		auto& source = *character.GetMesh();
		auto const& display = mannequin->GetVisibleMesh(source);
		Check(TEXT("게임 F4는 카메라 표시 모드를 바꾸지 않고 외형 전환"),view()==_viewMode && mannequin->IsEnabled());
		Check(TEXT("마네킹은 원본과 같은 골격으로 다른 메시를 표시"),
			&display != &source && !source.IsVisible() && IsValid(display.GetSkeletalMeshAsset())
			&& display.GetSkeletalMeshAsset()->GetSkeleton() == source.GetSkeletalMeshAsset()->GetSkeleton());
		Check(TEXT("F4로 애니메이션 인스턴스를 재생성하지 않음"),_mannequinPose.IsValid() && _mannequinPose.Get() == source.GetAnimInstance());
		Check(TEXT("마네킹의 골반은 원본 자세를 따라감"),display.GetBoneIndex(TEXT("Hips")) != INDEX_NONE
			&& display.GetBoneLocation(TEXT("Hips")).Equals(source.GetBoneLocation(TEXT("Hips")), .1F));
		Key(EKeys::F4,true,true);
		Capture(TEXT("MannequinMode"));
		break;
	}
	case 27:
	{
		Check(TEXT("F4를 계속 눌러도 다시 전환하지 않음"),mannequin->IsEnabled());
		Key(EKeys::F4,false);
		break;
	}
	case 28:
	{
		Key(EKeys::F4,true);
		break;
	}
	case 29:
	{
		Key(EKeys::F4,false);
		Check(TEXT("두 번째 F4는 원본을 복원"),!mannequin->IsEnabled() && character.GetMesh()->IsVisible());
		Finish();
		return;
	}
	default:
	{
		Check(TEXT("잘못된 검사 단계"),false);
		Finish();
		return;
	}
	}
	++_step;
	_elapsed=0;
}
