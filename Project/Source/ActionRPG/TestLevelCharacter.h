#pragma once

#include "CoreMinimal.h"
#include "Engine/Scene.h"
#include "GameFramework/Character.h"
#include "TestLevelCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UAnimSequence;
class UMaterialInterface;
class UTestLevelHUDWidget;
class APlayerController;
class UMeshComponent;
class APostProcessVolume;
class ALandscapeProxy;
class UTexture;
class UCharacterCombatComponent;
class UCharacterGarmentContactComponent;
class UCombatHitDetectionComponent;
class UCharacterDodgeComponent;
class UCombatHealthComponent;
class UCharacterTargetingComponent;
class UQuestProgressComponent;
class UIdleVariationComponent;
class IInputProcessor;
class FGameplayInputBindings;
class UGraphicsSettingsComponent;
class UCameraOcclusionComponent;
class UScreenshotModeComponent;
class UWadingMovementComponent;

UENUM(BlueprintType)
enum class ETestLevelLookStyle : uint8
{
	Original,
	Zelda,
	MabinogiMobile,
	TreeOfSavior
};

USTRUCT()
struct FTestLevelCelBinding
{
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<UMeshComponent> _mesh;
	UPROPERTY() TObjectPtr<UMaterialInterface> _original;
	UPROPERTY() TObjectPtr<UMaterialInterface> _stylized;
	UPROPERTY() TObjectPtr<UMaterialInterface> _mabinogi;
	UPROPERTY() TObjectPtr<UMaterialInterface> _treeOfSavior;
	UPROPERTY() int32 _slot = 0;
};

USTRUCT()
struct FMainSetFoliageBinding
{
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<UMeshComponent> _mesh;
	UPROPERTY() TObjectPtr<UMaterialInterface> _original;
	UPROPERTY() TObjectPtr<UMaterialInterface> _treeOfSavior;
	UPROPERTY() int32 _slot = 0;
};

// Unity TestLevel에서 가져온 이동과 카메라를 사용하는 플레이어.
UCLASS()
class ACTIONRPG_API ATestLevelCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ATestLevelCharacter();
	float GetCameraSetting(FName const id) const;
	void SetCameraSetting(FName const id, float const value);
	void RotateCamera(float const horizontal, float const vertical);
	void ResetCameraSettings();
	void CaptureCameraDefaults();
	TMap<FName, float> const& GetCameraDefaults() const { return _cameraDefaults; }
	FString GetCameraReadout() const;
	TMap<FName, float> const& GetLegacyCameraDefaults() const { return _legacyCameraDefaults; }
	TMap<FName, float> CaptureCameraSettings() const;
	bool ApplyCameraSettings(TMap<FName, float> const& values, FString& error);
	UFUNCTION(BlueprintCallable, Category = "주목") void ToggleTargeting();
	UFUNCTION(BlueprintCallable, Category = "주목") bool RequestQuickStep();
	UFUNCTION(BlueprintPure, Category = "주목") bool IsTargeting() const;
	virtual void Tick(float const deltaSeconds) override;
	virtual void CalcCamera(float const deltaSeconds, FMinimalViewInfo& viewInfo) override;

	UFUNCTION(BlueprintCallable, Category = "검증")
	void SetCameraStateForVerification(float const zoomAmount, float const orbitAngle, float const pitchAngle);

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void SetVirtualMovementInput(FVector2D const movementInput);

	UFUNCTION(BlueprintCallable, Category = "이동")
	void RequestJump();
	UFUNCTION(BlueprintCallable, Category = "공격")
	bool RequestAttack();
	UFUNCTION(BlueprintCallable, Category = "구르기")
	bool RequestDodge(FVector const direction, bool const moving);

	UFUNCTION(BlueprintCallable, Category = "스타일")
	void ToggleStylizedLook();

	UFUNCTION(BlueprintPure, Category = "스타일")
	bool IsStylizedLookEnabled() const;

	UFUNCTION(BlueprintPure, Category = "스타일")
	ETestLevelLookStyle GetLookStyle() const;

	UFUNCTION(BlueprintPure, Category = "HUD")
	float GetHealthRatio() const;

	UFUNCTION(BlueprintPure, Category = "HUD")
	FString GetHealthText() const;

	UFUNCTION(BlueprintPure, Category = "검증")
	int32 GetCelBindingCount() const;

	UFUNCTION(BlueprintCallable, Category = "검증")
	void InjectInputForVerification(FName const key, bool const pressed, float const amount);

	UFUNCTION(BlueprintPure, Category = "검증")
	FString GetHudVerificationState() const;

	UFUNCTION(BlueprintCallable, Category = "검증")
	void ExecuteHudActionForVerification(FString const& method, FString const& argument, int32 const index);

	UFUNCTION(BlueprintPure, Category = "검증")
	float GetCameraPitchForVerification() const;

	UFUNCTION(BlueprintCallable, Category = "검증")
	bool RouteJoystickForVerification(FString const& phase, FVector2D const offset);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type const reason) override;

private:
	friend class UGraphicsSettingsComponent;
	friend class UPlayerAppearanceComponent;
	friend class UPlayerAppearanceVerificationComponent;
	friend class UInputModeVerificationComponent;
	UPROPERTY(VisibleAnywhere, Category = "캐릭터") TObjectPtr<class UPlayerAppearanceComponent> _appearance;
	UPROPERTY(VisibleAnywhere, Category = "이동") TObjectPtr<UWadingMovementComponent> _wading;
	UPROPERTY(VisibleAnywhere, Category = "스크린샷") TObjectPtr<UScreenshotModeComponent> _screenshotMode;
	UPROPERTY(VisibleAnywhere, Category = "그래픽 설정") TObjectPtr<UGraphicsSettingsComponent> _graphicsSettings;
	TSharedPtr<IInputProcessor> _gameplayInputProcessor;
	TSharedPtr<FGameplayInputBindings> _gameplayInput;
	bool _consoleInputActive = false;
	UPROPERTY(VisibleAnywhere, Category = "의뢰") TObjectPtr<UQuestProgressComponent> _quest;
	UPROPERTY(VisibleAnywhere, Category = "대기 동작") TObjectPtr<UIdleVariationComponent> _idleVariation;
	UPROPERTY(VisibleAnywhere, Category = "주목") TObjectPtr<UCharacterTargetingComponent> _targeting;
	FVector2D _lastMovementInput = FVector2D::ZeroVector;
	float _targetingCameraBlend = 0;
	float _targetingOrbit = 0;
	float _targetingPitch = 25;
	FVector _targetingCameraOffset = FVector::ZeroVector;
	FVector _targetingLookOffset = FVector::ZeroVector;
	bool _targetingCameraInitialized = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "공격", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCharacterCombatComponent> _combat;
	UPROPERTY(VisibleAnywhere) TObjectPtr<class UCharacterGuardComponent> _guard;
	UPROPERTY(VisibleAnywhere, Category = "타격")
	TObjectPtr<UCombatHitDetectionComponent> _hitDetection;
	UPROPERTY(VisibleAnywhere, Category = "구르기")
	TObjectPtr<UCharacterDodgeComponent> _dodge;
	UPROPERTY(VisibleAnywhere, Category = "체력")
	TObjectPtr<UCombatHealthComponent> _health;
	UPROPERTY(VisibleAnywhere, Category = "의상 접촉")
	TObjectPtr<UCharacterGarmentContactComponent> _garmentContact;
	void UpdateCameraInput(float const deltaSeconds);
	void UpdateMovement(float const deltaSeconds);
	void UpdateCameraPose(float const deltaSeconds);
	FVector ApplyEarlyZoomFraming(FVector const& offset, FVector const& lookOffset) const;
	static FVector SlerpDirection(FVector const& from, FVector const& to, float const alpha);
	void ApplyLookStyle(ETestLevelLookStyle const style);
	void ApplySurfaceLook(ETestLevelLookStyle const pc, ETestLevelLookStyle const surfaces);
	void ApplyMainSetOptions(bool const foliage);
	void CacheMainSetLook();
	void ApplyMainSetLook(ETestLevelLookStyle const style);
	void CacheMainSetFoliage();
	void UpdateLookStyleIndicator() const;

	UPROPERTY(VisibleAnywhere, Category = "카메라")
	TObjectPtr<USpringArmComponent> _cameraArm;

	UPROPERTY(VisibleAnywhere, Category = "카메라")
	TObjectPtr<UCameraComponent> _camera;
	UPROPERTY(VisibleAnywhere, Category = "카메라")
	TObjectPtr<UCameraOcclusionComponent> _cameraOcclusion;

	UPROPERTY(Transient)
	TArray<FTestLevelCelBinding> _celBindings;

	UPROPERTY(Transient)
	TArray<FMainSetFoliageBinding> _mainSetFoliageBindings;

	UPROPERTY(Transient)
	TObjectPtr<UTestLevelHUDWidget> _hudWidget;

	UPROPERTY(Transient)
	TObjectPtr<APostProcessVolume> _mainSetPostProcess;

	UPROPERTY(Transient)
	TObjectPtr<ALandscapeProxy> _mainSetLandscape;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> _mainSetOriginalToon;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> _mainSetZeldaToon;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> _mainSetMabinogiToon;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> _mainSetTreeOfSaviorToon;

	UPROPERTY(Transient)
	TObjectPtr<UTexture> _mainSetOriginalGrassTexture;

	UPROPERTY(Transient)
	TObjectPtr<UTexture> _mainSetOriginalDirtTexture;

	UPROPERTY(Transient)
	TObjectPtr<UTexture> _mainSetToSGrassTexture;

	UPROPERTY(Transient)
	TObjectPtr<UTexture> _mainSetToSDirtTexture;


	FLinearColor _mainSetOriginalGrassTint = FLinearColor::White;
	FLinearColor _mainSetOriginalDirtTint = FLinearColor::White;
	FPostProcessSettings _originalCameraPostProcessSettings;
	float _originalCameraPostProcessWeight = 0.0F;
	int32 _mainSetToonIndex = INDEX_NONE;
	bool _mainSetHasGrassTint = false;
	bool _mainSetHasDirtTint = false;
	bool _celBindingsInitialized = false;
	float _styleCaptureElapsed = 0.0F;
	int32 _styleCaptureStep = 0;
	float _mainSetFoliageRefreshElapsed = 0.0F;

	UPROPERTY(EditAnywhere, Category = "이동", meta = (ClampMin = "0"))
	float _walkSpeed = 450.0F;

	UPROPERTY(EditAnywhere, Category = "이동", meta = (ClampMin = "0.1"))
	float _turnInterpolationSpeed = 12.0F;

	UPROPERTY(EditAnywhere, Category = "카메라", meta = (ClampMin = "0"))
	float _orbitSensitivity = 6.0F;

	UPROPERTY(EditAnywhere, Category = "카메라")
	FVector _defaultCameraOffset = FVector(-550.0F, -550.0F, 730.0F);

	UPROPERTY(EditAnywhere, Category = "카메라")
	FVector _trackingOriginOffset = FVector(0.0F, 0.0F, -50.0F);

	UPROPERTY(EditAnywhere, Category = "카메라", meta = (ClampMin = "0"))
	float _closeUpElevation = 200.0F;

	UPROPERTY(EditAnywhere, Category = "카메라", meta = (ClampMin = "0"))
	float _closeUpDistanceScale = 0.3F;

	UPROPERTY(EditAnywhere, Category = "카메라")
	FVector _faceLookOffset = FVector(0.0F, 0.0F, 160.0F);

	UPROPERTY(EditAnywhere, Category = "카메라", meta = (ClampMin = "1"))
	float _zoomOutDistanceScale = 1.6F;

	UPROPERTY(EditAnywhere, Category = "카메라", meta = (ClampMin = "0"))
	float _scrollSensitivity = 4.0F;

	UPROPERTY(EditAnywhere, Category = "카메라", meta = (ClampMin = "0"))
	float _zoomMoveSpeed = 2.0F;

	UPROPERTY(EditAnywhere, Category = "카메라", meta = (ClampMin = "1", ClampMax = "4"))
	float _zoomFramingLead = 2.0F;

	UPROPERTY(EditAnywhere, Category = "카메라", meta = (ClampMin = "0", ClampMax = "88"))
	float _behindPitchAngle = 18.0F;

	UPROPERTY(EditAnywhere, Category = "카메라", meta = (ClampMin = "18", ClampMax = "88"))
	float _topDownPitchAngle = 88.0F;

	UPROPERTY(EditAnywhere, Category = "카메라", meta = (ClampMin = "0"))
	float _pitchSensitivity = 6.0F;

	UPROPERTY(EditDefaultsOnly, Category = "애니메이션")
	TObjectPtr<UAnimSequence> _idleAnimation;

	UPROPERTY(EditDefaultsOnly, Category = "애니메이션")
	TObjectPtr<UAnimSequence> _runAnimation;

	UPROPERTY(EditDefaultsOnly, Category = "애니메이션")
	TObjectPtr<UAnimSequence> _jumpAnimation;

	UPROPERTY(Transient)
	float _targetZoomAmount = 0.0F;

	UPROPERTY(Transient)
	float _zoomAmount = 0.0F;

	UPROPERTY(Transient)
	float _orbitAngle = 0.0F;

	UPROPERTY(Transient)
	float _pitchAngle = 0.0F;


	float _cameraDragYawLock = 0.0F;
    float _cameraDragPitchLock = 0.0F;
	float _zoomAutoAngle = 0.0F;
	float _zoomAngleStart = 30.0F;
	float _zoomAngleEnd = 80.0F;
	float _zoomAngleMode = 0.0F;
	float _zoomAngleTarget = 10.0F;
	float _zoomAngleDelta = -20.0F;
	float _zoomAngleCurve = 1.0F;
	float _zoomAngleSpeed = 90.0F;
	float _zoomManualPolicy = 0.0F;
	float _zoomReturnPolicy = 0.0F;
	float _cameraTrackHorizontal = 0.0F;
	float _cameraTrackVertical = 0.0F;
	float _cameraCollisionEnabled = 0.0F;
	float _cameraCollisionIn = 30.0F;
	float _cameraCollisionOut = 5.0F;
	float _cameraLockWeight = 40.0F;
	float _cameraInvertY = 0.0F;
	float _automaticViewPitch = 0;
	float _zoomBaseViewPitch = 0;
	float _previousAutoZoom = 0;
	bool _automaticPitchInitialized = false;
	bool _manualZoomOverride = false;
	bool _holdingZoomPitch = false;
	FVector _smoothedTrackingOrigin = FVector::ZeroVector;
	float _collisionFraction = 1;
	FString _cameraReadout;
	float _defaultPitchAngle = 0.0F;
	UPROPERTY(EditAnywhere, Category = "카메라", meta = (ClampMin = "30", ClampMax = "100"))
	float _verticalFieldOfView = 60.0F;
	TMap<FName, float> _cameraDefaults;
	TMap<FName, float> _legacyCameraDefaults;
	float _cameraOcclusionDisplay = 0;
	float _cameraProjectionMode = 0;
	float _cameraOrthoWidth = 1900;
	float _cameraHeight = 0.0F;
	float _previousCharacterHeight = 0.0F;
	float _activeJumpHeightMeters = 0.0F;
	float _movingTime = 0.0F;
	bool _isRightDragging = false;
	bool _cameraInitialized = false;
	ETestLevelLookStyle _lookStyle = ETestLevelLookStyle::Original;
	UPROPERTY(EditInstanceOnly, Transient, Category = "검증")
	FVector2D _virtualMovementInput = FVector2D::ZeroVector;
	float _currentHealth = 3.0F;
	float _maximumHealth = 3.0F;
	FVector _spawnLocation = FVector::ZeroVector;
#if !UE_BUILD_SHIPPING
	// 개발 패키지의 검증 실행에서만 사용한다.
	void UpdateCameraTrackingVerification(float const deltaSeconds);
	bool _cameraTrackingVerificationEnabled = false;
	float _cameraTrackingVerificationTime = 0.0F;
	int32 _cameraTrackingVerificationPhase = -1;
	FVector _cameraTrackingActorLocation = FVector::ZeroVector;
	TArray<float> _cameraTrackingMaximumErrors = {0.0F, 0.0F, 0.0F, 0.0F};
	TArray<int32> _cameraTrackingSampleCounts = {0, 0, 0, 0};
#endif
};
