#include "TestLevelCharacter.h"
#include "MannequinAppearanceSubsystem.h"
#include "PlayerAppearanceComponent.h"
#include "PlayerAppearanceVerificationComponent.h"
#include "InputModeVerificationComponent.h"
#include "WadingMovementComponent.h"
#include "WadingVerificationComponent.h"
#include "MapCollisionVerificationComponent.h"
#include "WaterInteractionVerificationComponent.h"
#include "CameraNamedPresets.h"
#include "TestLevelHUDWidget.h"
#include "ScreenshotModeComponent.h"
#include "ScreenshotModeVerificationComponent.h"
#include "GameplayInputProcessor.h"
#include "GameplayInputPolicy.h"
#include "GameplayInputBindings.h"
#include "EnhancedInputComponent.h"
#include "ConsoleInputVerificationComponent.h"
#include "Framework/Application/SlateApplication.h"
#include "CharacterCombatComponent.h"
#include "CharacterGuardComponent.h"
#include "GuardVerificationComponent.h"
#include "CombatHitDetectionComponent.h"
#include "CharacterDodgeComponent.h"
#include "CharacterTargetingComponent.h"
#include "QuestProgressComponent.h"
#include "IdleVariationComponent.h"
#include "QuestVerificationComponent.h"
#include "IdleVariationVerificationComponent.h"
#include "AmbientNpcVerificationComponent.h"
#include "CharacterTargetingSettings.h"
#include "CameraSetting.h"
#include "CameraOcclusionComponent.h"
#include "CameraOcclusionVerificationComponent.h"
#include "CameraSettingsPreset.h"
#include "TargetableComponent.h"
#include "DodgeVerificationComponent.h"
#include "DirectionalDamageVerificationComponent.h"
#include "TargetingVerificationComponent.h"
#include "CharacterScaleVerificationComponent.h"
#include "CombatHealthComponent.h"
#include "TrainingVerificationComponent.h"
#include "CharacterGarmentContactComponent.h"
#include "GraphicsSettingsComponent.h"
#include "GraphicsSettingsParameters.h"

#include "Camera/CameraComponent.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/MeshComponent.h"
#include "EngineUtils.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "LandscapeProxy.h"
#include "LandscapeComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/ConstructorHelpers.h"

ATestLevelCharacter::ATestLevelCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	_appearance = CreateDefaultSubobject<UPlayerAppearanceComponent>(TEXT("PlayerAppearance"));
	_wading = CreateDefaultSubobject<UWadingMovementComponent>(TEXT("WadingMovement"));
	_screenshotMode = CreateDefaultSubobject<UScreenshotModeComponent>(TEXT("ScreenshotMode"));
	_graphicsSettings = CreateDefaultSubobject<UGraphicsSettingsComponent>(TEXT("GraphicsSettings"));
	_combat = CreateDefaultSubobject<UCharacterCombatComponent>(TEXT("CharacterCombat"));
	_guard = CreateDefaultSubobject<UCharacterGuardComponent>(TEXT("CharacterGuard"));
	_hitDetection = CreateDefaultSubobject<UCombatHitDetectionComponent>(TEXT("CombatHitDetection"));
	_dodge = CreateDefaultSubobject<UCharacterDodgeComponent>(TEXT("CharacterDodge"));
	_targeting = CreateDefaultSubobject<UCharacterTargetingComponent>(TEXT("CharacterTargeting"));
	_quest = CreateDefaultSubobject<UQuestProgressComponent>(TEXT("QuestProgress"));
	_idleVariation = CreateDefaultSubobject<UIdleVariationComponent>(TEXT("IdleVariation"));
	_health = CreateDefaultSubobject<UCombatHealthComponent>(TEXT("CombatHealth"));
	_health->_maximumHealth = 3.0F;
	_health->_autoRestore = false;
	_garmentContact = CreateDefaultSubobject<UCharacterGarmentContactComponent>(TEXT("CharacterGarmentContact"));
	GetCapsuleComponent()->InitCapsuleSize(30.0F, 50.0F);
	bUseControllerRotationYaw = false;
	JumpMaxCount = 2;

	auto& movement = *GetCharacterMovement();
	movement.MaxWalkSpeed = _walkSpeed;
	movement.MaxStepHeight = 30.0F;
	movement.SetWalkableFloorAngle(46.0F);
	movement.bOrientRotationToMovement = false;
	movement.AirControl = 0.65F;
	// 원본은 별도 적분식을 사용하므로 높이 2.3m를 초기 비교 기준으로 삼는다.
	movement.JumpZVelocity = FMath::Sqrt(2.0F * 980.0F * 230.0F);
	movement.BrakingDecelerationWalking = 2048.0F;

	_cameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
	_cameraArm->SetupAttachment(GetRootComponent());
	_cameraArm->TargetArmLength = 0.0F;
	_cameraArm->bEnableCameraLag = false;
	_cameraArm->bDoCollisionTest = false;
	_camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	_cameraOcclusion = CreateDefaultSubobject<UCameraOcclusionComponent>(TEXT("CameraOcclusion"));
	_camera->SetupAttachment(_cameraArm, USpringArmComponent::SocketName);
	_camera->SetAbsolute(true, true, false);
	_camera->SetFieldOfView(60.0F);
	_camera->bOverrideAspectRatioAxisConstraint = true;
	_camera->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);

	GetMesh()->SetRelativeLocation(FVector(0.0F, 0.0F, -50.0F));
	// Unity +Z 전방으로 제작된 GLTF를 Unreal +X 전방에 맞춘다.
	GetMesh()->SetRelativeRotation(FRotator(0.0F, -90.0F, 0.0F));
}

void ATestLevelCharacter::BeginPlay()
{
	Super::BeginPlay();
	_gameplayInput = MakeShared<FGameplayInputBindings>();
	if (IsValid(_targeting->_settings))
	{
		// 실행 중 조정이 공용 데이터 에셋이나 다른 캐릭터에 반영되지 않게 한다.
		_targeting->_settings = DuplicateObject<UCharacterTargetingSettings>(_targeting->_settings, this);
	}
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("VerifyInputModes")))
    {
        auto const verification=NewObject<UInputModeVerificationComponent>(this);
        AddInstanceComponent(verification);
        verification->RegisterComponent();
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("VerifyPlayerAppearance")))
    {
        auto const verification=NewObject<UPlayerAppearanceVerificationComponent>(this);
        AddInstanceComponent(verification);
        verification->RegisterComponent();
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("VerifyWading")))
    {
        TObjectPtr<UWadingVerificationComponent> const verification = NewObject<UWadingVerificationComponent>(this);
        AddInstanceComponent(verification);
        verification->RegisterComponent();
    }
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyWaterInteraction")))
	{
		TObjectPtr<UWaterInteractionVerificationComponent> const verification = NewObject<UWaterInteractionVerificationComponent>(this);
		AddInstanceComponent(verification);
		verification->RegisterComponent();
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyScreenshotMode")))
	{
		TObjectPtr<UScreenshotModeVerificationComponent> const verification = NewObject<UScreenshotModeVerificationComponent>(this);
		AddInstanceComponent(verification);
		verification->RegisterComponent();
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyCameraOcclusion")) || FParse::Param(FCommandLine::Get(), TEXT("CaptureCameraOcclusion")) || FParse::Param(FCommandLine::Get(), TEXT("CaptureRealOcclusion")) || FParse::Param(FCommandLine::Get(), TEXT("CaptureSilhouetteTerrain")) || FParse::Param(FCommandLine::Get(), TEXT("VerifyTreeSilhouette")))
	{
		TObjectPtr<UCameraOcclusionVerificationComponent> const verification = NewObject<UCameraOcclusionVerificationComponent>(this);
		AddInstanceComponent(verification);
		verification->RegisterComponent();
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyAmbientNpcs")))
	{
		TObjectPtr<UAmbientNpcVerificationComponent> const verification = NewObject<UAmbientNpcVerificationComponent>(this);
		AddInstanceComponent(verification);
		verification->RegisterComponent();
		verification->Initialize(*this);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyCharacterScale")))
	{
		TObjectPtr<UCharacterScaleVerificationComponent> const verification = NewObject<UCharacterScaleVerificationComponent>(this);
		AddInstanceComponent(verification);
		verification->RegisterComponent();
		verification->Initialize(*this);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyIdleReturn")))
	{
		TObjectPtr<UIdleVariationVerificationComponent> const verification = NewObject<UIdleVariationVerificationComponent>(this);
		AddInstanceComponent(verification);
		verification->RegisterComponent();
		verification->Initialize(*this);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyQuest")) || FParse::Param(FCommandLine::Get(), TEXT("VerifyQuestRestore")))
	{
		TObjectPtr<UQuestVerificationComponent> const verification = NewObject<UQuestVerificationComponent>(this);
		AddInstanceComponent(verification);
		verification->RegisterComponent();
		verification->Initialize(*this);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyGuard")))
	{
		TObjectPtr<UGuardVerificationComponent> const verification = NewObject<UGuardVerificationComponent>(this);
		AddInstanceComponent(verification);
		verification->RegisterComponent();
		verification->Initialize(*this);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyTargeting")))
	{
		TObjectPtr<UTargetingVerificationComponent> const verification = NewObject<UTargetingVerificationComponent>(this);
		AddInstanceComponent(verification);
		verification->RegisterComponent();
		verification->Initialize(*this);
	}
#endif
#if !UE_BUILD_SHIPPING
	_cameraTrackingVerificationEnabled = FParse::Param(FCommandLine::Get(), TEXT("VerifyCameraTracking"));
#endif
	_spawnLocation = GetActorLocation();
	UE_LOG(LogTemp, Display, TEXT("플레이어 시작 위치: %s"), *_spawnLocation.ToString());
	GetMesh()->SetRelativeRotation(FRotator(0.0F, -90.0F, 0.0F));
	_defaultPitchAngle = FMath::RadiansToDegrees(FMath::Atan2(
		_defaultCameraOffset.Z,
		FVector2D(_defaultCameraOffset.X, _defaultCameraOffset.Y).Size()));
	_pitchAngle = FMath::Clamp(_defaultPitchAngle, _behindPitchAngle, _topDownPitchAngle);
	if (GetWorld()->GetMapName().Contains(TEXT("MainSet_MMO"))
		|| GetWorld()->GetMapName().Contains(TEXT("MainSet08_MMO"))
		|| GetWorld()->GetMapName().Contains(TEXT("MainSet11_MMO"))
		|| GetWorld()->GetMapName().Contains(TEXT("MainSet14_MMO"))
		|| GetWorld()->GetMapName().Contains(TEXT("MainSet31_MMO")))
	{
		// MainSet의 들판이 보이도록 시작 카메라 각도를 설정한다.
		_orbitAngle = 270.0F;
		_pitchAngle = 30.0F;
	}
	float requestedOrbit = 0.0F;
	if (FParse::Value(FCommandLine::Get(), TEXT("MainSetOrbit="), requestedOrbit))
	{
		_orbitAngle = FMath::Fmod(requestedOrbit + 360.0F, 360.0F);
	}
	float requestedPitch = 0.0F;
	if (FParse::Value(FCommandLine::Get(), TEXT("MainSetPitch="), requestedPitch))
	{
		_pitchAngle = FMath::Clamp(requestedPitch, _behindPitchAngle, _topDownPitchAngle);
	}
	_previousCharacterHeight = GetActorLocation().Z;
	CaptureCameraDefaults();
	_legacyCameraDefaults = _cameraDefaults;
	auto initialCamera = FCameraNamedPresets::Imported(_legacyCameraDefaults);
	if (FParse::Value(FCommandLine::Get(), TEXT("MainSetOrbit="), requestedOrbit))
	{
		initialCamera[TEXT("Orbit")] = _orbitAngle;
	}
	if (FParse::Value(FCommandLine::Get(), TEXT("MainSetPitch="), requestedPitch))
	{
		initialCamera[TEXT("Pitch")] = _pitchAngle;
	}
	FString cameraError;
	if (!ApplyCameraSettings(initialCamera,cameraError))
	{
		UE_LOG(LogTemp, Warning, TEXT("초기 카메라 설정 적용 실패: %s"), *cameraError);
	}
	_defaultPitchAngle = _pitchAngle;
	CaptureCameraDefaults();
	UpdateCameraPose(0.0F);
	CacheMainSetLook();
	_graphicsSettings->InitializeForCharacter(*this);
	if (FParse::Param(FCommandLine::Get(), TEXT("TestCelPreview")))
	{
		ApplyLookStyle(ETestLevelLookStyle::Zelda);
	}
	if (TObjectPtr<APlayerController> const controller = Cast<APlayerController>(GetController()); IsValid(controller))
	{
		TSubclassOf<UTestLevelHUDWidget> const hudClass = LoadClass<UTestLevelHUDWidget>(nullptr, TEXT("/Game/UI/HUD/WBP_GameHUD.WBP_GameHUD_C"));
		_hudWidget = CreateWidget<UTestLevelHUDWidget>(controller, hudClass);
		if (IsValid(_hudWidget))
		{
			_hudWidget->AddToViewport(10);
			_screenshotMode->Initialize(*_hudWidget);
			UpdateLookStyleIndicator();
		}
		controller->bShowMouseCursor = true;
		FInputModeGameAndUI inputMode;
		inputMode.SetHideCursorDuringCapture(false);
		inputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		controller->SetInputMode(inputMode);
		if (IsValid(_hudWidget) && FSlateApplication::IsInitialized())
		{
			_gameplayInputProcessor = MakeShared<FGameplayInputProcessor>(*controller, *_hudWidget, _gameplayInput.ToSharedRef());
			FSlateApplication::Get().RegisterInputPreProcessor(_gameplayInputProcessor);
		}
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyMainSetStyles")) && IsValid(_mainSetPostProcess))
	{
		bool passed = true;
		for (int32 step = 0; step < 4; ++step)
		{
			auto const style = (step + 1) % 4;
			_graphicsSettings->SelectStyle(style);
			passed &= static_cast<int32>(_lookStyle) == style;
			TObjectPtr<UMaterialInterface> const actual = Cast<UMaterialInterface>(_mainSetPostProcess->Settings.WeightedBlendables.Array[_mainSetToonIndex].Object);
			passed &= IsValid(actual);
			// 통합 그래픽 설정은 같은 동적 재질의 값을 바꾸므로 재질 포인터 대신 화면 매개변수를 검사한다.
			if (IsValid(actual))
			{
				for (auto const& pair : GraphicsParameters::BackgroundScalars())
				{
					float value = 0;
					passed &= actual->GetScalarParameterValue(FHashedMaterialParameterInfo(pair.Value), value)
						&& FMath::IsNearlyEqual(value, _graphicsSettings->GetValue(pair.Key));
				}
			}
		}
		if (passed && _lookStyle == ETestLevelLookStyle::Original)
		{
			UE_LOG(LogTemp, Display, TEXT("MAIN_SET_STYLE_CYCLE_OK: 4단계 전환과 원복 성공"));
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("MAIN_SET_STYLE_CYCLE_FAILED: 4단계 전환 또는 원복 실패"));
		}
	}
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("VerifyMapCollision")))
    {
        TObjectPtr<UMapCollisionVerificationComponent> const verification = NewObject<UMapCollisionVerificationComponent>(this);
        AddInstanceComponent(verification);
        verification->RegisterComponent();
    }
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyConsoleInput")) || FParse::Param(FCommandLine::Get(), TEXT("VerifyEnhancedInput")))
	{
		TObjectPtr<UConsoleInputVerificationComponent> const verification = NewObject<UConsoleInputVerificationComponent>(this);
		AddInstanceComponent(verification);
		verification->RegisterComponent();
		verification->Initialize(*this);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyDirectionalDamage")))
	{
		TObjectPtr<UDirectionalDamageVerificationComponent> const verification = NewObject<UDirectionalDamageVerificationComponent>(this);
		AddInstanceComponent(verification);
		verification->RegisterComponent();
		verification->Initialize(*this);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyDodge")))
	{
		TObjectPtr<UDodgeVerificationComponent> const verification = NewObject<UDodgeVerificationComponent>(this);
		AddInstanceComponent(verification);
		verification->RegisterComponent();
		verification->Initialize(*this);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyTraining")))
	{
		TObjectPtr<UTrainingVerificationComponent> const verification = NewObject<UTrainingVerificationComponent>(this);
		AddInstanceComponent(verification);
		verification->RegisterComponent();
		verification->Initialize(*this);
	}
#endif
}

void ATestLevelCharacter::EndPlay(EEndPlayReason::Type const reason)
{
	if (_gameplayInputProcessor.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(_gameplayInputProcessor);
	}
	_gameplayInputProcessor.Reset();
	if (_gameplayInput.IsValid())
	{
		_gameplayInput->Shutdown();
	}
	_gameplayInput.Reset();
	Super::EndPlay(reason);
}

void ATestLevelCharacter::Tick(float const deltaSeconds)
{
	Super::Tick(deltaSeconds);
	TObjectPtr<APlayerController> const controller = Cast<APlayerController>(GetController());
	if (!IsValid(controller) || !controller->IsLocalController())
	{
		if (_gameplayInput.IsValid())
		{
			_gameplayInput->Shutdown();
		}
		return;
	}
	if (!_gameplayInput.IsValid())
	{
		return;
	}
	if (TObjectPtr<UEnhancedInputComponent> const input = Cast<UEnhancedInputComponent>(InputComponent); IsValid(input))
	{
		_gameplayInput->Initialize(*controller, *input);
	}
	_wading->UpdateResistance(deltaSeconds);
	_screenshotMode->Update();
	if (!GameplayInput::IsBlocked(*controller) && IsValid(_hudWidget) && _gameplayInput->Pressed(EGameplayAction::WorldMap))
	{
		_hudWidget->ToggleWorldMap();
	}
	auto const consoleOpen = GameplayInput::IsBlocked(*controller) || (IsValid(_hudWidget) && (_hudWidget->IsInputHelpOpen() || _hudWidget->IsWorldMapOpen() || _hudWidget->IsTODColorEditing()));
	if (!consoleOpen)
	{
		if (IsValid(_hudWidget) && _gameplayInput->Pressed(EGameplayAction::ToggleOrientation))
		{
			_hudWidget->ExecuteAction(TEXT("TogglePortraitMode"), TEXT(""), 0);
		}
		if (_gameplayInput->Pressed(EGameplayAction::ScreenshotMode))
		{
			_screenshotMode->SetScreenshotActive(!_screenshotMode->IsScreenshotActive());
		}
		if (_screenshotMode->IsScreenshotActive() && _gameplayInput->Pressed(EGameplayAction::ScreenshotExit))
		{
			_screenshotMode->SetScreenshotActive(false);
		}
		if (_screenshotMode->IsScreenshotActive() && _gameplayInput->Pressed(EGameplayAction::ScreenshotCapture))
		{
			_screenshotMode->RequestCapture();
		}
	}
	if (consoleOpen != _consoleInputActive)
	{
		// 입력 소유자가 바뀔 때 눌린 키가 다음 조작으로 이어지지 않게 정리한다.
		controller->FlushPressedKeys();
		_consoleInputActive = consoleOpen;
	}
	auto const selectionOpen = IsValid(_hudWidget) && _hudWidget->IsCharacterSelectionOpen();
	_gameplayInput->SetSuspended(consoleOpen || selectionOpen);
	if (consoleOpen || selectionOpen)
	{
		_virtualMovementInput = FVector2D::ZeroVector;
		_lastMovementInput = FVector2D::ZeroVector;
		_isRightDragging = false;
		ConsumeMovementInputVector();
		StopJumping();
		if (GetCharacterMovement()->IsMovingOnGround())
		{
			GetCharacterMovement()->StopMovementImmediately();
		}
	}
	else
	{
		UpdateCameraInput(deltaSeconds);
	}
	_targeting->Update(deltaSeconds);
	if (!consoleOpen && _gameplayInput->Pressed(EGameplayAction::Target))
	{
		if (!_targeting->UsesHoldMode() || !IsTargeting())
		{
			ToggleTargeting();
		}
	}
	if (_targeting->UsesHoldMode() && (_gameplayInput->Released(EGameplayAction::Target) || consoleOpen))
	{
		_targeting->Release();
	}
	if (!consoleOpen && (_gameplayInput->Pressed(EGameplayAction::PreviousTarget) || _gameplayInput->Pressed(EGameplayAction::NextTarget)))
	{
		_targeting->SwitchTarget(_gameplayInput->Pressed(EGameplayAction::PreviousTarget));
	}
#if !UE_BUILD_SHIPPING
	if (_cameraTrackingVerificationEnabled)
	{
		UpdateCameraTrackingVerification(deltaSeconds);
	}
#endif
	// Unity의 FOV는 세로 각도다. Unreal의 가로 FOV로 환산해 창 비율이 달라도 구도를 유지한다.
	int32 viewportWidth = 0;
	int32 viewportHeight = 0;
	controller->GetViewportSize(viewportWidth, viewportHeight);
	if (viewportWidth > 0 && viewportHeight > 0)
	{
		auto const aspect = static_cast<float>(viewportWidth) / viewportHeight;
		auto const horizontalFov = FMath::RadiansToDegrees(2.0F * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(_verticalFieldOfView * 0.5F)) * aspect));
		_camera->SetFieldOfView(horizontalFov);
	}
	_combat->SetAttackHeld(!consoleOpen && !_dodge->IsDodging() && _gameplayInput->Held(EGameplayAction::Attack) && (!IsValid(_hudWidget) || !_hudWidget->BlocksWorldAttack()));
	auto const guardBlocked = consoleOpen || (IsValid(_hudWidget) && _hudWidget->IsSettingsPanelOpen());
	_guard->UpdateGuard(deltaSeconds, _gameplayInput->Held(EGameplayAction::Guard), guardBlocked);
	if (!guardBlocked && _gameplayInput->Pressed(EGameplayAction::Guard))
	{
		_guard->BeginGuard();
	}
	if (!consoleOpen)
	{
		UpdateMovement(deltaSeconds);
	}
	_dodge->UpdateDodge(deltaSeconds);
	_combat->SetAttackHeld(!consoleOpen && !_dodge->IsDodging() && _gameplayInput->Held(EGameplayAction::Attack) && (!IsValid(_hudWidget) || !_hudWidget->BlocksWorldAttack()));
	_combat->UpdateCombat();
	auto const activity = consoleOpen || _gameplayInput->HasActivity() || !_virtualMovementInput.IsNearlyZero();
	if (activity)
	{
		_idleVariation->NotifyActivity();
	}
	_idleVariation->Update(deltaSeconds);
	if (!activity)
	{
		TArray<EGameplayAction> const idleKeys = {EGameplayAction::Idle1, EGameplayAction::Idle2, EGameplayAction::Idle3, EGameplayAction::Idle4, EGameplayAction::Idle5, EGameplayAction::Idle6};
		for (int32 index = 0; index < idleKeys.Num(); ++index)
		{
			if (_gameplayInput->Pressed(idleKeys[index]))
			{
				_idleVariation->Play(index);
				break;
			}
		}
	}
	if (!consoleOpen && _gameplayInput->Pressed(EGameplayAction::Attack) && (!IsValid(_hudWidget) || !_hudWidget->BlocksWorldAttack()))
	{
		RequestAttack();
	}
	if (_graphicsSettings->GetValue(TEXT("Foliage")) > .5F && IsValid(_mainSetPostProcess))
	{
		_mainSetFoliageRefreshElapsed += deltaSeconds;
		if (_mainSetFoliageRefreshElapsed >= 5.0F)
		{
			_mainSetFoliageRefreshElapsed = 0.0F;
			CacheMainSetFoliage();
			for (FMainSetFoliageBinding const& binding : _mainSetFoliageBindings)
			{
				if (IsValid(binding._mesh) && binding._mesh->GetMaterial(binding._slot) == binding._original)
				{
					binding._mesh->SetMaterial(binding._slot, binding._treeOfSavior);
				}
			}
		}
	}
	if (!consoleOpen && _gameplayInput->Pressed(EGameplayAction::Style))
	{
		_graphicsSettings->SelectNextPreset();
	}
    if (!consoleOpen && IsValid(_hudWidget) && _gameplayInput->Pressed(EGameplayAction::CameraPreset))
    {
        _hudWidget->SelectNextCameraPreset();
    }
	if (!consoleOpen && (!IsValid(_hudWidget) || (!_hudWidget->IsSettingsPanelOpen() && !_hudWidget->IsInputHelpOpen() && !_hudWidget->IsWorldMapOpen() && !_hudWidget->IsScreenshotModeActive())))
	{
		if (_gameplayInput->Pressed(EGameplayAction::Mannequin) && (!IsValid(_hudWidget) || !_hudWidget->IsCharacterSelectionOpen()))
		{
			auto const subsystem = MakeWeakObjectPtr(GetWorld()->GetSubsystem<UMannequinAppearanceSubsystem>());
			if (subsystem.IsValid())
			{
				subsystem->Toggle();
				if (IsValid(_hudWidget))
				{
					_hudWidget->ShowAppearanceNotice(subsystem->GetNotice());
				}
			}
		}
		if (_gameplayInput->Pressed(EGameplayAction::SeoyoonBody))
		{
			_appearance->CycleFamily(TEXT("Seoyoon"));
		}
		else if (_gameplayInput->Pressed(EGameplayAction::WithBody))
		{
			_appearance->CycleFamily(TEXT("With"));
		}
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("CaptureMainSetStyles")) && _styleCaptureStep < 4)
	{
		_styleCaptureElapsed += deltaSeconds;
		if (_styleCaptureElapsed >= 4.0F * (_styleCaptureStep + 1))
		{
			if (_styleCaptureStep > 0)
			{
				ToggleStylizedLook();
			}
			FString const filename = FPaths::ProjectSavedDir() / TEXT("Screenshots") /
				FString::Printf(TEXT("MainSet_Style_%d.png"), _styleCaptureStep);
			FScreenshotRequest::RequestScreenshot(filename, true, false);
			UE_LOG(LogTemp, Display, TEXT("MainSet 시각 검증 캡처 %d: 스타일 %d"), _styleCaptureStep, static_cast<int32>(_lookStyle));
			++_styleCaptureStep;
		}
	}

	if (GetActorLocation().Z < -2500.0F || (!consoleOpen && _gameplayInput->Pressed(EGameplayAction::ResetPosition)))
	{
		GetCharacterMovement()->StopMovementImmediately();
		SetActorLocation(_spawnLocation, false);
	}
	_gameplayInput->EndFrame();
}

void ATestLevelCharacter::CalcCamera(float const deltaSeconds, FMinimalViewInfo& viewInfo)
{
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("CaptureSilhouetteTerrain")) || FParse::Param(FCommandLine::Get(), TEXT("VerifyTreeSilhouette")) || FParse::Param(FCommandLine::Get(), TEXT("CaptureRealOcclusion")))
	{
		TObjectPtr<UCameraOcclusionVerificationComponent> const verification = FindComponentByClass<UCameraOcclusionVerificationComponent>();
		FVector camera;
		if (IsValid(verification) && verification->GetTerrainCamera(camera))
		{
			Super::CalcCamera(deltaSeconds, viewInfo);
			auto const focus = GetActorLocation() + FVector(0, 0, 20);
			viewInfo.Location = camera;
			viewInfo.Rotation = (focus - camera).Rotation();
			viewInfo.FOV = 45;
			viewInfo.bConstrainAspectRatio = false;
			_cameraOcclusion->UpdateVisibility(camera, focus, deltaSeconds);
			_cameraOcclusion->ApplyPostProcess(viewInfo);
			return;
		}
	}
#endif
	// 카메라 조회는 이동·물리 처리 뒤에 실행된다. 렌더링할 캐릭터의 현재 위치를 사용한다.
	UpdateCameraPose(deltaSeconds);
	Super::CalcCamera(deltaSeconds, viewInfo);
	_cameraOcclusion->ApplyPostProcess(viewInfo);
}

#if !UE_BUILD_SHIPPING
void ATestLevelCharacter::UpdateCameraTrackingVerification(float const deltaSeconds)
{
	_cameraTrackingVerificationTime += deltaSeconds;
	if (_cameraTrackingVerificationTime >= 12.0F)
	{
		auto passed = true;
		for (int32 index = 0; index < 4; ++index)
		{
			passed = passed && _cameraTrackingSampleCounts[index] > 4 && _cameraTrackingMaximumErrors[index] < 0.1F;
			UE_LOG(LogTemp, Display, TEXT("카메라 패키지 검증 구간 %d: 표본=%d, 최대 추적 차이=%.6fcm"),
				index, _cameraTrackingSampleCounts[index], _cameraTrackingMaximumErrors[index]);
		}
		UE_LOG(LogTemp, Display, TEXT("CAMERA_PACKAGE_TRACKING_CHECK %s"), passed ? TEXT("PASS") : TEXT("FAIL"));
		_cameraTrackingVerificationEnabled = false;
		_virtualMovementInput = FVector2D::ZeroVector;
		FPlatformMisc::RequestExit(false);
		return;
	}
	auto const phase = FMath::Min(3, static_cast<int32>(_cameraTrackingVerificationTime / 3.0F));
	auto const localTime = _cameraTrackingVerificationTime - phase * 3.0F;
	if (phase != _cameraTrackingVerificationPhase)
	{
		_cameraTrackingVerificationPhase = phase;
		GetCharacterMovement()->StopMovementImmediately();
		SetActorLocation(_spawnLocation, false);
	}
	if (localTime > 1.1F && localTime < 2.4F && GetVelocity().Size2D() > 100.0F)
	{
		auto const difference = GetActorLocation() - _cameraTrackingActorLocation;
		_cameraTrackingMaximumErrors[phase] = FMath::Max(_cameraTrackingMaximumErrors[phase], static_cast<float>(difference.Size2D()));
		++_cameraTrackingSampleCounts[phase];
	}
	constexpr int32 limits[] = {30, 60, 120};
	auto const limit = phase < 3 ? limits[phase] : static_cast<int32>(localTime / 0.2F) % 2 == 0 ? 30 : 90;
	TObjectPtr<UEngine> const engine = GEngine;
	if (IsValid(engine))
	{
		auto const command = FString::Printf(TEXT("t.MaxFPS %d"), limit);
		engine->Exec(GetWorld(), *command);
	}
	_virtualMovementInput = localTime > 0.7F && localTime < 2.5F ? FVector2D(0.0F, 1.0F) : FVector2D::ZeroVector;
}
#endif

void ATestLevelCharacter::SetCameraStateForVerification(
	float const zoomAmount,
	float const orbitAngle,
	float const pitchAngle)
{
	_targetZoomAmount = FMath::Clamp(zoomAmount, -1.0F, 1.0F);
	_zoomAmount = _targetZoomAmount;
	_orbitAngle = FMath::Fmod(orbitAngle + 360.0F, 360.0F);
	_pitchAngle = FMath::Clamp(pitchAngle, _behindPitchAngle, _topDownPitchAngle);
}

void ATestLevelCharacter::SetVirtualMovementInput(FVector2D const movementInput)
{
	TObjectPtr<APlayerController> const controller = Cast<APlayerController>(GetController());
	_virtualMovementInput = IsValid(controller) && GameplayInput::IsBlocked(*controller) ? FVector2D::ZeroVector : movementInput.GetClampedToMaxSize(1.0F);
}

void ATestLevelCharacter::ToggleStylizedLook()
{
	auto constexpr styleCount = 4;
	auto const next = (static_cast<uint8>(_lookStyle) + 1) % styleCount;
	ApplyLookStyle(static_cast<ETestLevelLookStyle>(next));
}

bool ATestLevelCharacter::IsStylizedLookEnabled() const
{
	return _lookStyle != ETestLevelLookStyle::Original;
}

ETestLevelLookStyle ATestLevelCharacter::GetLookStyle() const
{
	return _lookStyle;
}

float ATestLevelCharacter::GetHealthRatio() const
{
	return _health->GetHealthRatio();
}

int32 ATestLevelCharacter::GetCelBindingCount() const
{
	return _celBindings.Num();
}

bool ATestLevelCharacter::RouteJoystickForVerification(FString const& phase, FVector2D const offset)
{
	return IsValid(_hudWidget) && _hudWidget->RouteJoystickForVerification(phase,offset);
}

void ATestLevelCharacter::RequestJump()
{
	if (TObjectPtr<APlayerController> const controller = Cast<APlayerController>(GetController()); IsValid(controller) && GameplayInput::IsBlocked(*controller))
	{
		return;
	}
	if (IsTargeting())
	{
		RequestQuickStep();
		return;
	}
	if (_combat->IsAttacking() || _dodge->IsDodging() || _guard->IsKicking())
	{
		return;
	}
	_guard->CancelGuard();
	auto const scale = GetMesh()->GetComponentScale().GetAbsMax();
	auto const jumpHeight = (JumpCurrentCount > 0 ? 150.0F : 230.0F) * scale;
	auto& movement = *GetCharacterMovement();
	movement.JumpZVelocity = FMath::Sqrt(2.0F * FMath::Abs(movement.GetGravityZ()) * jumpHeight);
	_activeJumpHeightMeters = jumpHeight / 100.0F;
	Jump();
}

bool ATestLevelCharacter::RequestAttack()
{
	if (TObjectPtr<APlayerController> const controller = Cast<APlayerController>(GetController()); IsValid(controller) && GameplayInput::IsBlocked(*controller))
	{
		return false;
	}
	_idleVariation->NotifyActivity();
	return _combat->RequestAttack();
}

bool ATestLevelCharacter::IsTargeting() const
{
	return IsValid(_targeting) && _targeting->IsLocked();
}

void ATestLevelCharacter::ToggleTargeting()
{
	if (TObjectPtr<APlayerController> const controller = Cast<APlayerController>(GetController()); IsValid(controller) && GameplayInput::IsBlocked(*controller))
	{
		return;
	}
	_targeting->Toggle();
	if (IsTargeting())
	{
		_targetingOrbit = 0;
		_targetingPitch = 25;
		_targetingCameraInitialized = false;
	}
	else
	{
		_orbitAngle = GetActorRotation().Yaw - (-_defaultCameraOffset).Rotation().Yaw;
	}
}

bool ATestLevelCharacter::RequestQuickStep()
{
	if (TObjectPtr<APlayerController> const controller = Cast<APlayerController>(GetController()); IsValid(controller) && GameplayInput::IsBlocked(*controller))
	{
		return false;
	}
	return IsTargeting() && _dodge->RequestQuickStep(_lastMovementInput);
}

bool ATestLevelCharacter::RequestDodge(FVector const direction, bool const moving)
{
	if (TObjectPtr<APlayerController> const controller = Cast<APlayerController>(GetController()); IsValid(controller) && GameplayInput::IsBlocked(*controller))
	{
		return false;
	}
	return _dodge->RequestDodge(direction, moving);
}

FString ATestLevelCharacter::GetHealthText() const
{
	return FString::Printf(TEXT("%g / %g"), _health->GetHealth(), _health->_maximumHealth);
}

void ATestLevelCharacter::InjectInputForVerification(FName const key, bool const pressed, float const amount)
{
	if (TObjectPtr<APlayerController> const controller = Cast<APlayerController>(GetController()); IsValid(controller))
	{
		auto const input = FKey(key);
		if (input.IsAxis1D())
		{
			controller->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,input,amount,1.0F/60,1,FPlatformTime::Cycles64()));
		}
		else
		{
			controller->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,input,pressed ? IE_Pressed : IE_Released,pressed ? 1.0F : 0.0F,false,FPlatformTime::Cycles64()));
		}
	}
}

FString ATestLevelCharacter::GetHudVerificationState() const
{
	return IsValid(_hudWidget) ? _hudWidget->GetHudVerificationState() : TEXT("HUD 없음");
}

void ATestLevelCharacter::ExecuteHudActionForVerification(FString const& method, FString const& argument, int32 const index)
{
	if (IsValid(_hudWidget))
	{
		_hudWidget->ExecuteAction(method,argument,index);
	}
}

float ATestLevelCharacter::GetCameraPitchForVerification() const
{
	return _pitchAngle;
}

void ATestLevelCharacter::ApplyLookStyle(ETestLevelLookStyle const style)
{
	if (_graphicsSettings->IsReady())
	{
		_graphicsSettings->SelectStyle(static_cast<int32>(style));
	}
	else
	{
		// 플레이 시작 전 에디터의 재질 순환 검사도 기존 방식으로 동작한다.
		ApplySurfaceLook(style, style);
		_lookStyle = style;
		ApplyMainSetLook(style);
		UpdateLookStyleIndicator();
	}
}

void ATestLevelCharacter::ApplySurfaceLook(ETestLevelLookStyle const pc, ETestLevelLookStyle const surfaces)
{

	if ((pc != ETestLevelLookStyle::Original || surfaces != ETestLevelLookStyle::Original) && !_celBindingsInitialized)
	{
		for (TActorIterator<AActor> actor(GetWorld()); actor; ++actor)
		{
			TArray<TObjectPtr<UMeshComponent>> meshes;
			actor->GetComponents(meshes);
			for (auto const& mesh : meshes)
			{
				for (int32 slot=0;slot<mesh->GetNumMaterials();++slot)
				{
					TObjectPtr<UMaterialInterface> const original = mesh->GetMaterial(slot);
					if (!IsValid(original) || !original->GetPathName().StartsWith(TEXT("/Game/Ported/TestLevel/")))
					{
						continue;
					}
					auto const path = FString::Printf(TEXT("/Game/Ported/TestLevel/StylizedLook/MI_Cel_%s.MI_Cel_%s"),*original->GetName(),*original->GetName());
					TObjectPtr<UMaterialInterface> const stylized = LoadObject<UMaterialInterface>(nullptr,*path,nullptr,LOAD_NoWarn);
					if (IsValid(stylized))
					{
						FTestLevelCelBinding binding;
						binding._mesh=mesh;
						binding._original=original;
						binding._stylized=stylized;
						binding._mabinogi=LoadObject<UMaterialInterface>(
							nullptr,*FString::Printf(TEXT("/Game/Ported/TestLevel/StylizedLook/MI_Mabinogi_Cel_%s.MI_Mabinogi_Cel_%s"),*original->GetName(),*original->GetName()),nullptr,LOAD_NoWarn);
						binding._treeOfSavior=LoadObject<UMaterialInterface>(
							nullptr,*FString::Printf(TEXT("/Game/Ported/TestLevel/StylizedLook/MI_TreeOfSavior_Cel_%s.MI_TreeOfSavior_Cel_%s"),*original->GetName(),*original->GetName()),nullptr,LOAD_NoWarn);
						binding._slot=slot;
						_celBindings.Add(binding);
					}
				}
			}
		}
		_celBindingsInitialized = true;
	}
	for (auto const& binding : _celBindings)
	{
		if (!IsValid(binding._mesh))
		{
			continue;
		}
		TObjectPtr<UMaterialInterface> const current = binding._mesh->GetMaterial(binding._slot);
		// 실행 중 다른 시스템이 교체한 재질은 덮어쓰지 않는다.
		if (current == binding._original || current == binding._stylized || current == binding._mabinogi || current == binding._treeOfSavior)
		{
			TObjectPtr<UMaterialInterface> target = binding._original;
			auto const style = binding._mesh->GetOwner() == this ? pc : surfaces;
			switch (style)
			{
			case ETestLevelLookStyle::Zelda: target = binding._stylized; break;
			case ETestLevelLookStyle::MabinogiMobile: target = binding._mabinogi; break;
			case ETestLevelLookStyle::TreeOfSavior: target = binding._treeOfSavior; break;
			default: break;
			}
			if (IsValid(target))
			{
				binding._mesh->SetMaterial(binding._slot,target);
			}
		}
	}
}

void ATestLevelCharacter::CacheMainSetLook()
{
	_originalCameraPostProcessSettings = _camera->PostProcessSettings;
	_originalCameraPostProcessWeight = _camera->PostProcessBlendWeight;
	for (TActorIterator<APostProcessVolume> volume(GetWorld()); volume; ++volume)
	{
		auto const& blendables = volume->Settings.WeightedBlendables.Array;
		for (int32 index = 0; index < blendables.Num(); ++index)
		{
			TObjectPtr<UObject> const object = blendables[index].Object;
			if (!IsValid(object) || !object->GetPathName().StartsWith(TEXT("/Game/StylizedProvencal/Materials/MI_PP_ToonShading.")))
			{
				continue;
			}
			_mainSetPostProcess = *volume;
			_mainSetToonIndex = index;
			_mainSetOriginalToon = Cast<UMaterialInterface>(object);
			break;
		}
		if (IsValid(_mainSetPostProcess))
		{
			break;
		}
	}
	if (!IsValid(_mainSetPostProcess))
	{
		return;
	}

	_mainSetZeldaToon = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/Ported/MainSet/StylizedLook/MI_MainSet_Zelda_Toon.MI_MainSet_Zelda_Toon"));
	_mainSetMabinogiToon = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/Ported/MainSet/StylizedLook/MI_MainSet_Mabinogi_Toon.MI_MainSet_Mabinogi_Toon"));
	_mainSetTreeOfSaviorToon = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/Ported/MainSet/StylizedLook/MI_MainSet_TreeOfSavior_Toon.MI_MainSet_TreeOfSavior_Toon"));
	_mainSetToSGrassTexture = LoadObject<UTexture>(nullptr,
		TEXT("/Game/Ported/MainSet/StylizedLook/Textures/T_ToS_MeadowWatercolor.T_ToS_MeadowWatercolor"));
	_mainSetToSDirtTexture = LoadObject<UTexture>(nullptr,
		TEXT("/Game/Ported/MainSet/StylizedLook/Textures/T_ToS_EarthWatercolor.T_ToS_EarthWatercolor"));
	for (TActorIterator<ALandscapeProxy> landscape(GetWorld()); landscape; ++landscape)
	{
		_mainSetLandscape = *landscape;
		TObjectPtr<UMaterialInterface> const material = landscape->GetLandscapeMaterial();
		if (IsValid(material))
		{
			// 배경별 원본 텍스처를 보관해 스타일 복귀 때 이전 맵의 흙색을 덮어쓰지 않는다.
			auto const cacheTexture = [&](FName const name, TObjectPtr<UTexture>& texture)
			{
				FMaterialParameterMetadata value;
				if (material->GetParameterValue(EMaterialParameterType::Texture, FMaterialParameterInfo(name), value))
				{
					TObjectPtr<UTexture> const actual = Cast<UTexture>(value.Value.AsTextureObject());
					if (IsValid(actual))
					{
						texture = actual;
					}
				}
			};
			cacheTexture(TEXT("L2 Albedo"), _mainSetOriginalGrassTexture);
			cacheTexture(TEXT("L1 Albedo"), _mainSetOriginalDirtTexture);
			_mainSetHasGrassTint = material->GetVectorParameterValue(
				FHashedMaterialParameterInfo(FName(TEXT("L2 Albedo Tint"))), _mainSetOriginalGrassTint);
			_mainSetHasDirtTint = material->GetVectorParameterValue(
				FHashedMaterialParameterInfo(FName(TEXT("L1 Albedo Tint"))), _mainSetOriginalDirtTint);
		}
		break;
	}
	int32 dynamicLandscapeMaterials = 0;
	if (IsValid(_mainSetLandscape))
	{
		TArray<TObjectPtr<ULandscapeComponent>> components;
		_mainSetLandscape->GetComponents(components);
		for (TObjectPtr<ULandscapeComponent> const& component : components)
		{
			dynamicLandscapeMaterials += component->MaterialInstancesDynamic.Num();
		}
	}
	UE_LOG(LogTemp, Display, TEXT("MainSet 스타일 준비: 포스트프로세스 %s, 지형 %s, 동적 지형 재질 %d개"),
		IsValid(_mainSetPostProcess) ? TEXT("연결") : TEXT("없음"),
		IsValid(_mainSetLandscape) ? TEXT("연결") : TEXT("없음"), dynamicLandscapeMaterials);
}

void ATestLevelCharacter::ApplyMainSetLook(ETestLevelLookStyle const style)
{
	_camera->PostProcessSettings = _originalCameraPostProcessSettings;
	_camera->PostProcessBlendWeight = _originalCameraPostProcessWeight;
	if (!IsValid(_mainSetPostProcess) || !_mainSetPostProcess->Settings.WeightedBlendables.Array.IsValidIndex(_mainSetToonIndex))
	{
		return;
	}
	TObjectPtr<UMaterialInterface> toon = _mainSetOriginalToon;
	FLinearColor grass = _mainSetOriginalGrassTint;
	FLinearColor dirt = _mainSetOriginalDirtTint;
	float saturation = 1.0F;
	float contrast = 1.0F;
	FLinearColor gain = FLinearColor::White;
	switch (style)
	{
	case ETestLevelLookStyle::Zelda:
		toon = _mainSetZeldaToon;
		grass = FLinearColor(0.96F, 1.02F, 0.88F);
		dirt = FLinearColor(0.88F, 0.75F, 0.68F);
		saturation = 1.07F;
		contrast = 1.07F;
		gain = FLinearColor(1.04F, 1.02F, 0.96F);
		break;
	case ETestLevelLookStyle::MabinogiMobile:
		toon = _mainSetMabinogiToon;
		grass = FLinearColor(0.95F, 1.01F, 0.91F);
		dirt = FLinearColor(0.95F, 0.83F, 0.69F);
		saturation = 1.04F;
		contrast = 0.87F;
		gain = FLinearColor(1.06F, 1.05F, 1.02F);
		break;
	case ETestLevelLookStyle::TreeOfSavior:
		toon = _mainSetTreeOfSaviorToon;
		grass = FLinearColor::White;
		dirt = FLinearColor::White;
		saturation = 0.98F;
		contrast = 0.97F;
		gain = FLinearColor(1.03F, 1.01F, 0.97F);
		break;
	default:
		break;
	}
	if (!IsValid(toon))
	{
		UE_LOG(LogTemp, Warning, TEXT("MainSet 스타일 재질 누락: %d"), static_cast<int32>(style));
		return;
	}
	if (style == ETestLevelLookStyle::TreeOfSavior)
	{
		_mainSetFoliageRefreshElapsed = 0.0F;
		CacheMainSetFoliage();
	}
	for (FMainSetFoliageBinding const& binding : _mainSetFoliageBindings)
	{
		if (!IsValid(binding._mesh))
		{
			continue;
		}
		TObjectPtr<UMaterialInterface> const current = binding._mesh->GetMaterial(binding._slot);
		if (current == binding._original || current == binding._treeOfSavior)
		{
			binding._mesh->SetMaterial(binding._slot,
				style == ETestLevelLookStyle::TreeOfSavior ? binding._treeOfSavior : binding._original);
		}
	}
	_mainSetPostProcess->Settings.WeightedBlendables.Array[_mainSetToonIndex].Object = toon;
	if (IsValid(_mainSetLandscape))
	{
		if (IsValid(_mainSetOriginalGrassTexture) && IsValid(_mainSetToSGrassTexture))
		{
			_mainSetLandscape->SetLandscapeMaterialTextureParameterValue(FName(TEXT("L2 Albedo")),
				style == ETestLevelLookStyle::TreeOfSavior ? _mainSetToSGrassTexture : _mainSetOriginalGrassTexture);
		}
		if (IsValid(_mainSetOriginalDirtTexture) && IsValid(_mainSetToSDirtTexture))
		{
			_mainSetLandscape->SetLandscapeMaterialTextureParameterValue(FName(TEXT("L1 Albedo")),
				style == ETestLevelLookStyle::TreeOfSavior ? _mainSetToSDirtTexture : _mainSetOriginalDirtTexture);
		}
		if (_mainSetHasGrassTint)
		{
			_mainSetLandscape->SetLandscapeMaterialVectorParameterValue(FName(TEXT("L2 Albedo Tint")), grass);
		}
		if (_mainSetHasDirtTint)
		{
			_mainSetLandscape->SetLandscapeMaterialVectorParameterValue(FName(TEXT("L1 Albedo Tint")), dirt);
		}
	}
	if (style != ETestLevelLookStyle::Original)
	{
		auto& settings = _camera->PostProcessSettings;
		settings.bOverride_ColorSaturation = true;
		settings.ColorSaturation = FVector4(saturation, saturation, saturation, 1.0F);
		settings.bOverride_ColorContrast = true;
		settings.ColorContrast = FVector4(contrast, contrast, contrast, 1.0F);
		settings.bOverride_ColorGain = true;
		settings.ColorGain = FVector4(gain.R, gain.G, gain.B, 1.0F);
		if (style == ETestLevelLookStyle::TreeOfSavior)
		{
			// 따뜻한 햇빛과 청록빛 그늘을 분리하고 원본 표면의 질감을 남긴다.
			settings.bOverride_ColorGainShadows = true;
			settings.ColorGainShadows = FVector4(0.87F, 1.00F, 1.10F, 1.0F);
			settings.bOverride_ColorGainHighlights = true;
			settings.ColorGainHighlights = FVector4(1.10F, 1.04F, 0.88F, 1.0F);
			settings.bOverride_FilmGrainIntensity = true;
			settings.FilmGrainIntensity = 0.08F;
		}
		_camera->PostProcessBlendWeight = 1.0F;
	}
	UE_LOG(LogTemp, Display, TEXT("MainSet 그래픽 스타일 %d: 후처리·지형색 갱신"), static_cast<int32>(style));
}

void ATestLevelCharacter::ApplyMainSetOptions(bool const foliage)
{
	// 설정값은 공통 적용부에서 전달하고 프리셋에 따른 보정을 겹치지 않는다.
	_camera->PostProcessSettings = _originalCameraPostProcessSettings;
	_camera->PostProcessBlendWeight = _originalCameraPostProcessWeight;
	if (IsValid(_mainSetPostProcess) && _mainSetPostProcess->Settings.WeightedBlendables.Array.IsValidIndex(_mainSetToonIndex))
	{
		_mainSetPostProcess->Settings.WeightedBlendables.Array[_mainSetToonIndex].Object = _mainSetOriginalToon;
	}
	if (foliage)
	{
		CacheMainSetFoliage();
	}
	for (auto const& binding : _mainSetFoliageBindings)
	{
		if (IsValid(binding._mesh))
		{
			auto const current = binding._mesh->GetMaterial(binding._slot);
			if (current == binding._original || current == binding._treeOfSavior)
			{
				binding._mesh->SetMaterial(binding._slot, foliage ? binding._treeOfSavior : binding._original);
			}
		}
	}
}

void ATestLevelCharacter::CacheMainSetFoliage()
{
	int32 added = 0;
	for (TActorIterator<AActor> actor(GetWorld()); actor; ++actor)
	{
		TArray<TObjectPtr<UMeshComponent>> meshes;
		actor->GetComponents(meshes);
		for (TObjectPtr<UMeshComponent> const& mesh : meshes)
		{
			for (int32 slot = 0; slot < mesh->GetNumMaterials(); ++slot)
			{
				TObjectPtr<UMaterialInterface> const original = mesh->GetMaterial(slot);
				if (!IsValid(original) || !original->GetPathName().StartsWith(TEXT("/Game/StylizedProvencal/Materials/MI_")))
				{
					continue;
				}
				FString const name = original->GetName();
				if (!name.StartsWith(TEXT("MI_Grass")) && !name.StartsWith(TEXT("MI_Flora"))
					&& !name.StartsWith(TEXT("MI_Tree_Flora")))
				{
					continue;
				}
				bool alreadyBound = false;
				for (FMainSetFoliageBinding const& binding : _mainSetFoliageBindings)
				{
					if (binding._mesh == mesh && binding._slot == slot)
					{
						alreadyBound = true;
						break;
					}
				}
				if (alreadyBound)
				{
					continue;
				}
				FString const path = FString::Printf(
					TEXT("/Game/Ported/MainSet/StylizedLook/Foliage/MI_ToS_%s.MI_ToS_%s"), *name, *name);
				TObjectPtr<UMaterialInterface> const variant = LoadObject<UMaterialInterface>(nullptr, *path, nullptr, LOAD_NoWarn);
				if (IsValid(variant))
				{
					FMainSetFoliageBinding binding;
					binding._mesh = mesh;
					binding._original = original;
					binding._treeOfSavior = variant;
					binding._slot = slot;
					_mainSetFoliageBindings.Add(binding);
					++added;
				}
			}
		}
	}
	if (added > 0)
	{
		UE_LOG(LogTemp, Display, TEXT("트오세 식생 재질 연결: 신규 %d개, 전체 %d개"), added, _mainSetFoliageBindings.Num());
	}
}

void ATestLevelCharacter::UpdateLookStyleIndicator() const
{
	if (!IsValid(_hudWidget))
	{
		return;
	}
	if (_graphicsSettings->IsReady() && (_graphicsSettings->IsUserPreset() || _graphicsSettings->IsModified()))
	{
		auto const names = _graphicsSettings->GetPresetNames();
		auto const label = names[_graphicsSettings->GetSelectedPreset()] + (_graphicsSettings->IsModified() ? TEXT(" · 조정") : TEXT(""));
		_hudWidget->SetLookStyleLabel(label, FLinearColor(.12F, .15F, .19F, .88F));
		return;
	}
	switch (_lookStyle)
	{
	case ETestLevelLookStyle::Zelda:
	{
		_hudWidget->SetLookStyleLabel(TEXT("젤다풍"),FLinearColor(.28F,.20F,.08F,.88F));
		break;
	}
	case ETestLevelLookStyle::MabinogiMobile:
	{
		_hudWidget->SetLookStyleLabel(TEXT("마비노기 모바일풍"),FLinearColor(.08F,.27F,.23F,.88F));
		break;
	}
	case ETestLevelLookStyle::TreeOfSavior:
	{
		_hudWidget->SetLookStyleLabel(TEXT("트리 오브 세이비어풍"),FLinearColor(.22F,.17F,.29F,.88F));
		break;
	}
	default:
	{
		_hudWidget->SetLookStyleLabel(TEXT("원본"),FLinearColor(.12F,.15F,.19F,.88F));
		break;
	}
	}
}

void ATestLevelCharacter::UpdateCameraInput(float const deltaSeconds)
{
	bool const blocked = IsValid(_hudWidget) && _hudWidget->BlocksCameraInput();
	float wheelInput = 0.0F;
	if (!blocked && _gameplayInput->Pressed(EGameplayAction::ZoomIn))
	{
		wheelInput = 0.1F;
	}
	else if (!blocked && _gameplayInput->Pressed(EGameplayAction::ZoomOut))
	{
		wheelInput = -0.1F;
	}
	_targetZoomAmount = FMath::Clamp(_targetZoomAmount + wheelInput * _scrollSensitivity, -1.0F, 1.0F);
	_zoomAmount = FMath::FInterpConstantTo(_zoomAmount, _targetZoomAmount, deltaSeconds, _zoomMoveSpeed);
	if (blocked)
	{
		_isRightDragging = false;
		return;
	}

	bool const rightMouseHeld = _gameplayInput->Held(EGameplayAction::Orbit);
	if (rightMouseHeld)
	{
		if (_isRightDragging)
		{
			RotateCamera(_gameplayInput->Value(EGameplayAction::LookX), _gameplayInput->Value(EGameplayAction::LookY));
		}
		_isRightDragging = true;
	}
	else
	{
		_isRightDragging = false;
	}
}

void ATestLevelCharacter::RotateCamera(float const horizontal, float const vertical)
{
	if (!FMath::IsFinite(horizontal) || !FMath::IsFinite(vertical))
	{
		return;
	}
	auto const yawInput = _cameraDragYawLock>0.5F ? 0.0F : horizontal;
    auto const allowedVertical = _cameraDragPitchLock>0.5F ? 0.0F : vertical;
    // 잠근 축은 수동 제어 알림과 줌 자동 각도 개입 전에 제거한다.
    if (FMath::IsNearlyZero(yawInput) && FMath::IsNearlyZero(allowedVertical))
    {
        return;
    }
    auto const pitchInput = allowedVertical * (_cameraInvertY > 0.5F ? -1.0F : 1.0F);
	if (!FMath::IsNearlyZero(yawInput) || !FMath::IsNearlyZero(allowedVertical))
	{
		_cameraOcclusion->NotifyManualControl();
	}
	if (IsTargeting())
	{
		_targetingOrbit = FMath::Clamp(_targetingOrbit + yawInput * _orbitSensitivity, -35.0F, 35.0F);
		_targetingPitch = FMath::Clamp(_targetingPitch - pitchInput * _pitchSensitivity, 15.0F, 50.0F);
	}
	else
	{
		if (_zoomAutoAngle > 0.5F && (_zoomAmount > FMath::Min(0.0F, _zoomAngleStart * 0.01F) || _holdingZoomPitch) && (!FMath::IsNearlyZero(yawInput) || !FMath::IsNearlyZero(pitchInput)))
		{
			if (_zoomManualPolicy < 0.5F)
			{
				_manualZoomOverride = true;
				_holdingZoomPitch = true;
			}
			auto const change = -pitchInput * _pitchSensitivity;
			_automaticViewPitch = FMath::Clamp(_automaticViewPitch + change, -60.0F, 85.0F);
			_zoomBaseViewPitch = FMath::Clamp(_zoomBaseViewPitch + change, -60.0F, 85.0F);
			// 절대 목표 방식에서도 수동 회전만큼 목표를 이동하여 보정이 입력을 되돌리지 않게 한다.
			if (_zoomManualPolicy > 0.5F)
			{
				if (_zoomAngleMode < 0.5F)
				{
					_zoomAngleTarget = FMath::Clamp(_zoomAngleTarget + change, -60.0F, 85.0F);
				}
			}
		}
		_orbitAngle = FMath::Fmod(_orbitAngle + yawInput * _orbitSensitivity + 360.0F, 360.0F);
		_pitchAngle = FMath::Clamp(_pitchAngle - pitchInput * _pitchSensitivity, _behindPitchAngle, _topDownPitchAngle);
	}
}

void ATestLevelCharacter::UpdateMovement(float const deltaSeconds)
{

	// 키보드와 조이스틱을 합치되 아날로그 입력 크기를 보존한다.
	auto const keyboardDirection = _gameplayInput->Movement();
	auto const direction = (keyboardDirection + _virtualMovementInput).GetClampedToMaxSize(1.0F);
	_lastMovementInput = direction;
	auto const defaultMovementYaw = (-_defaultCameraOffset).Rotation().Yaw;
	auto const cameraBasis = FRotationMatrix(FRotator(0.0F, defaultMovementYaw + _orbitAngle, 0.0F));
	// 가드의 방어 방향은 고정하지만 이동 입력은 화면의 수평 방향을 따른다.
	FVector viewLocation;
	FRotator viewRotation;
	TObjectPtr<APlayerController> const player = Cast<APlayerController>(GetController());
	if (IsValid(player))
	{
		player->GetPlayerViewPoint(viewLocation, viewRotation);
	}
	auto const cameraForward = IsValid(player) ? FRotator(0, viewRotation.Yaw, 0).Vector() : cameraBasis.GetUnitAxis(EAxis::X);
	auto const forward = _guard->LocksFacing() ? cameraForward : (IsTargeting() ? _targeting->GetForward() : cameraBasis.GetUnitAxis(EAxis::X));
	auto const right = FVector::CrossProduct(FVector::UpVector, forward);
	auto const movementDirection = (forward * direction.X + right * direction.Y).GetSafeNormal();
	if (_gameplayInput->Pressed(EGameplayAction::Dodge))
	{
		RequestDodge(movementDirection, !direction.IsNearlyZero() || GetVelocity().SizeSquared2D() > 25.0F);
	}
	_dodge->NotifyMovementInput(!direction.IsNearlyZero());
	if (_dodge->IsMovementLocked())
	{
		_movingTime = 0;
		return;
	}
	_combat->NotifyMovementInput(!direction.IsNearlyZero());
	if (!movementDirection.IsNearlyZero())
	{
		if (!_combat->IsAttacking() && !_guard->IsKicking())
		{
			AddMovementInput(movementDirection,direction.Size());
		}
	}
	if (!_guard->LocksFacing() && (!_dodge->IsDodging() || _dodge->IsRunningRecovery()) && (IsTargeting() || !movementDirection.IsNearlyZero()))
	{
		auto const desired = IsTargeting() ? _targeting->GetForward() : movementDirection;
		auto const currentYaw = GetActorRotation().Yaw;
		auto const yawDelta = FMath::FindDeltaAngleDegrees(currentYaw, desired.Rotation().Yaw);
		auto const turnAlpha = 1.0F - FMath::Exp(-_turnInterpolationSpeed * deltaSeconds);
		auto const turning = yawDelta * turnAlpha;
		auto const swing = IsTargeting() && _combat->IsAttacking() && _combat->GetAttackProgress() > 0.25F;
		auto const step = swing ? FMath::Clamp(turning, -100.0F * deltaSeconds, 100.0F * deltaSeconds) : turning;
		SetActorRotation(FRotator(0, currentYaw + step, 0));
	}
	_movingTime = direction.IsNearlyZero() ? 0.0F : _movingTime + deltaSeconds;
	GetCharacterMovement()->MaxWalkSpeed = (_guard->IsGuarding() ? _guard->GetMovementSpeed() * GetMesh()->GetComponentScale().GetAbsMax() : IsTargeting() ? (IsValid(_targeting->_settings) ? _targeting->_settings->_movementSpeed : 180.0F) : _walkSpeed * (_movingTime >= 1.0F ? 1.2F : 1.0F)) * _wading->GetSpeedScale();

	if (_gameplayInput->Pressed(EGameplayAction::JumpOrQuickStep))
	{
		RequestJump();
	}
	if (_gameplayInput->Released(EGameplayAction::JumpOrQuickStep))
	{
		StopJumping();
	}
}

float ATestLevelCharacter::GetCameraSetting(FName const id) const
{
    if (id == TEXT("OcclusionDisplay"))
    {
        return _cameraOcclusion->GetDisplay();
    }
#define CAMERA_SETTING(key, label, group, minimum, maximum, step, expression) \
	if (id == TEXT(#key)) \
	{ \
		return static_cast<float>(expression); \
	}
#include "CameraSettings.inl"
#undef CAMERA_SETTING
	return 0;
}

void ATestLevelCharacter::CaptureCameraDefaults()
{
	for (auto const& setting : GetCameraSettings())
	{
		_cameraDefaults.Add(setting._id, GetCameraSetting(setting._id));
	}
}

TMap<FName, float> ATestLevelCharacter::CaptureCameraSettings() const
{
	TMap<FName, float> values;
	for (auto const& setting : GetCameraSettings())
	{
		values.Add(setting._id, GetCameraSetting(setting._id));
	}
	return values;
}

bool ATestLevelCharacter::ApplyCameraSettings(TMap<FName, float> const& values, FString& error)
{
	if (!FCameraSettingsPreset::Validate(values, error))
	{
		return false;
	}
	// 모든 값을 먼저 검증하고 함께 적용하여 제한값의 변경 순서에 영향을 받지 않는다.
#define CAMERA_SETTING(key, label, group, minimum, maximum, step, expression) expression = values[TEXT(#key)];
#include "CameraSettings.inl"
#undef CAMERA_SETTING
	_cameraOcclusion->ApplyDisplay(_cameraOcclusionDisplay);
	_zoomAmount = _targetZoomAmount;
	_automaticPitchInitialized = false;
	_manualZoomOverride = false;
	_holdingZoomPitch = false;
	_previousAutoZoom = 0;
	_cameraInitialized = false;
	_cameraOcclusion->ResetCameraState();
	UpdateCameraPose(0);
	_idleVariation->NotifyActivity();
	return true;
}

void ATestLevelCharacter::ResetCameraSettings()
{
	// 연결된 최소·최대 제한을 중간 상태에서 적용하면 초기 각도가 잘릴 수 있다.
#define CAMERA_SETTING(key, label, group, minimum, maximum, step, expression) \
	if (_cameraDefaults.Contains(TEXT(#key))) \
	{ \
		expression = _cameraDefaults[TEXT(#key)]; \
	}
#include "CameraSettings.inl"
#undef CAMERA_SETTING
	_cameraOcclusion->ApplyDisplay(_cameraOcclusionDisplay);
	_zoomAmount = _targetZoomAmount;
	_automaticPitchInitialized = false;
	_manualZoomOverride = false;
	_holdingZoomPitch = false;
	_previousAutoZoom = 0;
	_cameraInitialized = false;
	_cameraOcclusion->ResetCameraState();
	UpdateCameraPose(0);
	_idleVariation->NotifyActivity();
}

void ATestLevelCharacter::SetCameraSetting(FName const id, float const value)
{
	if (!FMath::IsFinite(value))
	{
		return;
	}
#define CAMERA_SETTING(key, label, group, minimum, maximum, step, expression) \
	if (id == TEXT(#key)) \
	{ \
		expression = FMath::Clamp(value, static_cast<float>(minimum), static_cast<float>(maximum)); \
	}
#include "CameraSettings.inl"
#undef CAMERA_SETTING
    if (id == TEXT("OcclusionDisplay"))
    {
        _cameraOcclusion->ApplyDisplay(_cameraOcclusionDisplay);
    }

	if (id == TEXT("MinPitch"))
	{
		_topDownPitchAngle = FMath::Max(_topDownPitchAngle, _behindPitchAngle + 1);
	}
	else if (id == TEXT("MaxPitch"))
	{
		_behindPitchAngle = FMath::Min(_behindPitchAngle, _topDownPitchAngle - 1);
	}
	if (id == TEXT("LockDistance"))
	{
		_targeting->_settings->_maximumCameraDistance = FMath::Max(_targeting->_settings->_maximumCameraDistance, _targeting->_settings->_cameraDistance);
	}
	else if (id == TEXT("LockMaxDistance"))
	{
		_targeting->_settings->_cameraDistance = FMath::Min(_targeting->_settings->_cameraDistance, _targeting->_settings->_maximumCameraDistance);
	}
	if (id == TEXT("AngleStart"))
	{
		_zoomAngleStart = FMath::Min(_zoomAngleStart, _zoomAngleEnd - 1);
	}
	else if (id == TEXT("AngleEnd"))
	{
		_zoomAngleEnd = FMath::Max(_zoomAngleEnd, _zoomAngleStart + 1);
	}
	if (!GetCameraSettingChoices(id).IsEmpty() && value != FMath::RoundToFloat(value))
	{
		SetCameraSetting(id, FMath::RoundToFloat(value));
		return;
	}
	if (id == TEXT("AutoAngle") || id == TEXT("Pitch"))
	{
		_automaticPitchInitialized = false;
		_manualZoomOverride = false;
		_holdingZoomPitch = false;
	}
	_pitchAngle = FMath::Clamp(_pitchAngle, _behindPitchAngle, _topDownPitchAngle);
	_cameraInitialized = false;
	_cameraOcclusion->ResetCameraState();
	UpdateCameraPose(0);
	_idleVariation->NotifyActivity();
}

void ATestLevelCharacter::UpdateCameraPose(float const deltaSeconds)
{
	auto const closeUpOffset = FVector(
		_defaultCameraOffset.X * _closeUpDistanceScale,
		_defaultCameraOffset.Y * _closeUpDistanceScale,
		_closeUpElevation);
	auto const zoomOutOffset = _defaultCameraOffset * _zoomOutDistanceScale;
	auto zoomedOffset = _zoomAmount >= 0.0F
		? FMath::Lerp(_defaultCameraOffset, closeUpOffset, _zoomAmount)
		: FMath::Lerp(_defaultCameraOffset, zoomOutOffset, -_zoomAmount);
	_camera->SetProjectionMode(_cameraProjectionMode>0.5F ? ECameraProjectionMode::Orthographic : ECameraProjectionMode::Perspective);
	_camera->SetAutoCalculateOrthoPlanes(true);
	_camera->bUpdateOrthoPlanes = true;
	float const distance = zoomedOffset.Size();
	if (_cameraProjectionMode>0.5F)
	{
		int32 width = 0;
		int32 height = 0;
		TObjectPtr<APlayerController> const controller = Cast<APlayerController>(GetController());
		if (IsValid(controller))
		{
			controller->GetViewportSize(width,height);
		}
		auto const aspect = height>0 ? float(width)/height : 16.0F/9.0F;
		// 기준 폭은 16:9 가로 범위이며 화면 회전 중에도 세로 범위를 유지한다.
		_camera->SetOrthoWidth(_cameraOrthoWidth*(distance/_defaultCameraOffset.Size())*aspect/(16.0F/9.0F));
	}
	auto horizontalDirection = FVector(zoomedOffset.X, zoomedOffset.Y, 0.0F).GetSafeNormal();
	if (horizontalDirection.IsNearlyZero())
	{
		horizontalDirection = FVector(-1, -1, 0).GetSafeNormal();
	}
	float const pitchRadians = FMath::DegreesToRadians(_pitchAngle);
	zoomedOffset = horizontalDirection * (FMath::Cos(pitchRadians) * distance);
	zoomedOffset.Z = FMath::Sin(pitchRadians) * distance;
	auto const lookOffset = _zoomAmount > 0.0F
		? FMath::Lerp(FVector::ZeroVector, _faceLookOffset, _zoomAmount)
		: FVector::ZeroVector;
	if (_zoomAutoAngle <= 0.5F)
	{
		zoomedOffset = ApplyEarlyZoomFraming(zoomedOffset, lookOffset);
		_automaticPitchInitialized = false;
		_manualZoomOverride = false;
		_holdingZoomPitch = false;
	}
	else
	{
		// 시작이 음수이면 기본 시점보다 먼 구간에도 같은 보정·복귀 규칙을 적용한다.
		auto const angleOrigin = FMath::Min(0.0F, _zoomAngleStart * 0.01F);
		if (!_automaticPitchInitialized)
		{
			_zoomBaseViewPitch = _pitchAngle;
			_automaticViewPitch = -static_cast<float>((zoomedOffset * -1 + lookOffset).Rotation().Pitch);
			_previousAutoZoom = _zoomAmount;
			_automaticPitchInitialized = true;
		}
		if (_zoomAmount <= angleOrigin && _previousAutoZoom <= angleOrigin && !_holdingZoomPitch)
		{
			_zoomBaseViewPitch = _pitchAngle;
			_manualZoomOverride = false;
			_holdingZoomPitch = false;
		}
		if (_zoomAmount <= angleOrigin && _previousAutoZoom > angleOrigin && _manualZoomOverride)
		{
			_manualZoomOverride = false;
		}
		if (_zoomAmount > angleOrigin && _previousAutoZoom <= angleOrigin && _holdingZoomPitch)
		{
			_zoomBaseViewPitch = _automaticViewPitch;
			_holdingZoomPitch = false;
			_manualZoomOverride = false;
		}
		if (_zoomReturnPolicy > 0.5F && _zoomAmount < _previousAutoZoom && _previousAutoZoom > angleOrigin)
		{
			_holdingZoomPitch = true;
		}
		if (_zoomAmount > _previousAutoZoom && !_manualZoomOverride)
		{
			_holdingZoomPitch = false;
		}
		auto progress = FMath::Clamp((_zoomAmount * 100 - _zoomAngleStart) / FMath::Max(1.0F, _zoomAngleEnd - _zoomAngleStart), 0.0F, 1.0F);
		if (_zoomAngleCurve == 1)
		{
			progress = progress * progress * (3 - 2 * progress);
		}
		else if (_zoomAngleCurve == 2)
		{
			progress = 1 - FMath::Square(1 - progress);
		}
		else if (_zoomAngleCurve == 3)
		{
			progress = FMath::Square(progress);
		}
		auto const target = _zoomAngleMode < 0.5F ? _zoomAngleTarget : FMath::Clamp(_zoomBaseViewPitch + _zoomAngleDelta, -60.0F, 85.0F);
		auto const desired = _holdingZoomPitch ? _automaticViewPitch : FMath::Lerp(_zoomBaseViewPitch, target, progress);
		_automaticViewPitch = deltaSeconds > 0 ? FMath::FInterpConstantTo(_automaticViewPitch, desired, deltaSeconds, _zoomAngleSpeed) : desired;
		// 주시점과 거리를 유지한 채 함께 회전하여 캐릭터가 화면 밖으로 밀리지 않게 한다.
		auto const viewDistance = FMath::Max(20.0, (zoomedOffset - lookOffset).Size());
		auto const angle = FMath::DegreesToRadians(_automaticViewPitch);
		zoomedOffset = lookOffset + horizontalDirection * (FMath::Cos(angle) * viewDistance) + FVector::UpVector * (FMath::Sin(angle) * viewDistance);
	}
	_previousAutoZoom = _zoomAmount;
	auto const orbitRotation = FQuat(FVector::UpVector, FMath::DegreesToRadians(_orbitAngle));
	auto const finalOffset = orbitRotation.RotateVector(zoomedOffset);
	auto const worldLookOffset = orbitRotation.RotateVector(lookOffset);
	auto const desiredTrackingOrigin = GetActorLocation() + _trackingOriginOffset;
	if (!_cameraInitialized || deltaSeconds <= 0)
	{
		_smoothedTrackingOrigin = desiredTrackingOrigin;
		_collisionFraction = 1;
	}
	auto const horizontalAlpha = _cameraTrackHorizontal <= 0 ? 1.0F : 1 - FMath::Exp(-_cameraTrackHorizontal * deltaSeconds);
	auto const verticalAlpha = _cameraTrackVertical <= 0 ? 1.0F : 1 - FMath::Exp(-_cameraTrackVertical * deltaSeconds);
	_smoothedTrackingOrigin.X = FMath::Lerp(_smoothedTrackingOrigin.X, desiredTrackingOrigin.X, horizontalAlpha);
	_smoothedTrackingOrigin.Y = FMath::Lerp(_smoothedTrackingOrigin.Y, desiredTrackingOrigin.Y, horizontalAlpha);
	_smoothedTrackingOrigin.Z = FMath::Lerp(_smoothedTrackingOrigin.Z, desiredTrackingOrigin.Z, verticalAlpha);
	auto const trackingOrigin = _smoothedTrackingOrigin;
#if !UE_BUILD_SHIPPING
	if (_cameraTrackingVerificationEnabled)
	{
		_cameraTrackingActorLocation = GetActorLocation();
	}
#endif
	auto cameraLocation = trackingOrigin + finalOffset;
	bool const cameraOverrideActive = _zoomAutoAngle > 0.5F || _isRightDragging || !FMath::IsNearlyZero(_zoomAmount)
		|| !FMath::IsNearlyZero(_targetZoomAmount) || !FMath::IsNearlyEqual(_pitchAngle, _defaultPitchAngle);
	if (!_cameraInitialized)
	{
		_cameraHeight = cameraLocation.Z;
		_cameraInitialized = true;
	}
	else if (!cameraOverrideActive && _cameraTrackVertical <= 0)
	{
		float const verticalDeltaMeters = FMath::Abs(GetActorLocation().Z - _previousCharacterHeight) / 100.0F;
		if (GetCharacterMovement()->Velocity.Z <= 0.0F)
		{
			_activeJumpHeightMeters = 0.0F;
		}
		float const correction = _activeJumpHeightMeters > 0.0F ? _activeJumpHeightMeters : verticalDeltaMeters * 10.0F;
		float const alpha = FMath::Clamp(deltaSeconds * (1.0F + 3.0F * correction), 0.0F, 1.0F);
		_cameraHeight = FMath::Lerp(_cameraHeight, cameraLocation.Z, alpha);
		cameraLocation.Z = _cameraHeight;
	}
	else
	{
		_cameraHeight = cameraLocation.Z;
	}
	_previousCharacterHeight = GetActorLocation().Z;
	auto viewPoint = trackingOrigin + worldLookOffset;
	auto const locked = IsTargeting();
	auto const settings = _targeting->_settings;
	auto const transitionSpeed = IsValid(settings) ? settings->_transitionSpeed : 7.0F;
	_targetingCameraBlend = FMath::FInterpTo(_targetingCameraBlend, locked ? 1.0F : 0.0F, deltaSeconds, transitionSpeed);
	if (locked)
	{
		auto const targetOffset = _targeting->GetFocusLocation() - trackingOrigin;
		auto const maximum = IsValid(settings) ? settings->_maximumCameraDistance : 1050.0F;
		auto const minimum = IsValid(settings) ? settings->_cameraDistance : 480.0F;
		auto const lockDistance = FMath::Clamp(static_cast<float>(targetOffset.Size2D() * 0.65 + 300), minimum, maximum)
			* FMath::Lerp(1.25F, 0.8F, (_zoomAmount + 1) * 0.5F);
		auto const yaw = _targeting->GetForward().Rotation().Yaw + _targetingOrbit;
		auto const offset = -FRotator(-_targetingPitch, yaw, 0).Vector() * lockDistance + FVector(0, 0, 45);
		auto const focus = targetOffset * (_cameraLockWeight / 100) + FVector(0, 0, 35);
		if (!_targetingCameraInitialized)
		{
			_targetingCameraOffset = offset;
			_targetingLookOffset = focus;
			_targetingCameraInitialized = true;
		}
		_targetingCameraOffset = FMath::VInterpTo(_targetingCameraOffset, offset, deltaSeconds, transitionSpeed);
		_targetingLookOffset = FMath::VInterpTo(_targetingLookOffset, focus, deltaSeconds, transitionSpeed);
	}
	if (_targetingCameraBlend > 0.001F)
	{
		cameraLocation = FMath::Lerp(cameraLocation, trackingOrigin + _targetingCameraOffset, _targetingCameraBlend);
		viewPoint = FMath::Lerp(viewPoint, trackingOrigin + _targetingLookOffset, _targetingCameraBlend);
	}
	auto const intendedDistance = FVector::Distance(cameraLocation, viewPoint);
	float aspectRatio = 16.0F / 9.0F;
	if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
	{
		auto const size = GEngine->GameViewport->Viewport->GetSizeXY();
		aspectRatio = static_cast<float>(size.X) / FMath::Max(1, size.Y);
	}
	cameraLocation = _cameraOcclusion->ResolveCamera(viewPoint, cameraLocation, deltaSeconds,
		_cameraCollisionEnabled > 0.5F, _isRightDragging, _cameraCollisionIn, _cameraCollisionOut, _verticalFieldOfView, aspectRatio);
	_collisionFraction = FMath::Clamp(static_cast<float>(FVector::Distance(cameraLocation, viewPoint) / FMath::Max(1.0, intendedDistance)), 0.0F, 1.0F);
	auto const cameraRotation = (viewPoint - cameraLocation).Rotation();
	_camera->SetWorldLocationAndRotation(cameraLocation, cameraRotation);
	_cameraOcclusion->UpdateVisibility(cameraLocation, GetActorLocation() + FVector(0, 0, 35), deltaSeconds,
        _cameraProjectionMode > .5F ? cameraRotation.Vector() : FVector::ZeroVector);
	_cameraReadout = FString::Printf(TEXT("실제 거리 %.0f cm  ·  시선 %.1f도  ·  줌 %.0f%%\n%s%s"),
		FVector::Distance(cameraLocation, viewPoint), -cameraRotation.Pitch, _zoomAmount * 100,
		IsTargeting() ? TEXT("주목 구도") : (_zoomAutoAngle <= 0.5F ? TEXT("기존 구도") : (_manualZoomOverride ? TEXT("수동 회전 우선") : (_holdingZoomPitch ? TEXT("현재 시선 유지") : TEXT("줌 각도 보정")))),
		_collisionFraction < 0.999F ? TEXT(" · 벽 충돌 거리 제한 중") : TEXT(""));
	_cameraReadout += TEXT("\n") + _cameraOcclusion->GetReadout();
}

FVector ATestLevelCharacter::ApplyEarlyZoomFraming(FVector const& offset, FVector const& lookOffset) const
{
	if (_zoomAmount <= 0.0F || _zoomAmount >= 1.0F || _zoomFramingLead <= 1.0F)
	{
		return offset;
	}
	float const distance = offset.Size();
	auto const orbitDirection = offset.GetSafeNormal();
	auto const closeUpOffset = FVector(
		_defaultCameraOffset.X * _closeUpDistanceScale,
		_defaultCameraOffset.Y * _closeUpDistanceScale,
		_closeUpElevation);
	auto const closeUpView = orbitDirection * closeUpOffset.Size() - _faceLookOffset;
	if (distance <= lookOffset.Size() || closeUpView.IsNearlyZero())
	{
		return offset;
	}
	float const framingProgress = 1.0F - FMath::Pow(1.0F - _zoomAmount, _zoomFramingLead);
	auto const viewDirection = SlerpDirection(orbitDirection, closeUpView.GetSafeNormal(), framingProgress);
	float const projection = FVector::DotProduct(lookOffset, viewDirection);
	float const discriminant = projection * projection + distance * distance - lookOffset.SizeSquared();
	float const viewDistance = -projection + FMath::Sqrt(FMath::Max(0.0F, discriminant));
	auto result = lookOffset + viewDirection * viewDistance;
	float const minimumHeight = FMath::Min(offset.Z, distance * FMath::Sin(FMath::DegreesToRadians(_behindPitchAngle)));
	if (result.Z < minimumHeight)
	{
		auto const horizontal = FVector(result.X, result.Y, 0.0F).GetSafeNormal();
		result = horizontal * FMath::Sqrt(FMath::Max(0.0F, distance * distance - minimumHeight * minimumHeight));
		result.Z = minimumHeight;
	}
	return result;
}

FVector ATestLevelCharacter::SlerpDirection(FVector const& from, FVector const& to, float const alpha)
{
	float const dot = FMath::Clamp(FVector::DotProduct(from, to), -1.0F, 1.0F);
	float const angle = FMath::Acos(dot);
	if (FMath::IsNearlyZero(angle))
	{
		return from;
	}
	auto const relative = (to - from * dot).GetSafeNormal();
	return (from * FMath::Cos(angle * alpha) + relative * FMath::Sin(angle * alpha)).GetSafeNormal();
}

FString ATestLevelCharacter::GetCameraReadout() const
{
	return _cameraReadout;
}
