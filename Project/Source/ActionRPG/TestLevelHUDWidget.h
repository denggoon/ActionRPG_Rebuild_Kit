#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Dom/JsonValue.h"
#include "Components/Button.h"
#include "Components/CanvasPanelSlot.h"
#include "TestLevelHUDWidget.generated.h"

class UCanvasPanel;
class UBorder;
class USizeBox;
class UTextBlock;
class URichTextBlock;
class UImage;
class UCameraSettingsWidget;
class UTimeOfDaySettingsWidget;
class UGraphicsSettingsWidget;
class UInputHelpWidget;
class URegionMapWidget;
class SEditableText;
class UScaleBox;
class UTestLevelHUDWidget;
class UCanvasPanelSlot;

struct FPortraitHudSlotState
{
	FAnchorData _layout;
	bool _autoSize = false;
	int32 _order = 0;
};

UCLASS()
class ACTIONRPG_API UTestLevelHUDButton : public UButton
{
	GENERATED_BODY()
public:
	UTestLevelHUDButton();
};

// 버튼별 Unity 영구 이벤트의 인자를 보존한다.
UCLASS()
class ACTIONRPG_API UTestLevelHUDAction : public UObject
{
	GENERATED_BODY()
public:
	UPROPERTY() TObjectPtr<UTestLevelHUDWidget> _owner;
	FString _method;
	FString _argument;
	int32 _index = 0;
	UFUNCTION() void Execute();
};

// 프리팹에서 추출한 계층과 앵커를 그대로 재구성한다.
UCLASS()
class ACTIONRPG_API UTestLevelHUDWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(FGeometry const& geometry, float const deltaSeconds) override;
	virtual FReply NativeOnMouseButtonDown(FGeometry const& geometry, FPointerEvent const& event) override;
	virtual FReply NativeOnMouseMove(FGeometry const& geometry, FPointerEvent const& event) override;
	virtual FReply NativeOnMouseButtonUp(FGeometry const& geometry, FPointerEvent const& event) override;
	virtual void NativeOnMouseCaptureLost(FCaptureLostEvent const& event) override;
	virtual FReply NativeOnTouchStarted(FGeometry const& geometry, FPointerEvent const& event) override;
	virtual FReply NativeOnTouchMoved(FGeometry const& geometry, FPointerEvent const& event) override;
	virtual FReply NativeOnTouchEnded(FGeometry const& geometry, FPointerEvent const& event) override;
	void ExecuteAction(FString const& method, FString const& argument, int32 const index);
	bool BlocksWorldAttack() const;
	bool IsInputHelpOpen() const;
	bool IsSettingsPanelOpen() const;
	bool IsTODColorEditing() const;
	bool HandleInputHelpKey(FKey const key, bool const pressed, bool const repeat);
	bool HandleMapKey(FKey const key,bool const pressed,bool const repeat);
	bool IsWorldMapOpen() const;
	UFUNCTION() void ToggleWorldMap();
	UFUNCTION() void ToggleInputHelp();
	bool IsScreenshotModeActive() const;
	void PrepareScreenshotMode();
	void ShowScreenshotNotice(FString const& message);
	void ShowAppearanceNotice(FString const& message);
	void SetEngineInputMode(bool const engineMode);
	bool IsEngineInputMode() const { return _engineInputMode; }
	bool IsEngineInputBadgeVisible() const;
	UFUNCTION() void StartScreenshotMode();
	bool BlocksCameraInput() const;
	UFUNCTION() void ToggleCameraSettings();
	UFUNCTION() void ToggleTODSettings();
	UFUNCTION() void ToggleGraphicsSettings();
	UFUNCTION() void ToggleCharacterSelection();
	bool IsCharacterSelectionOpen() const;
	UPROPERTY(Transient) TObjectPtr<class UPlayerCharacterSelectionWidget> _characterSelection;
	UPROPERTY(Transient) TObjectPtr<UButton> _characterMenuButton;
	UPROPERTY(Transient) TObjectPtr<UGraphicsSettingsWidget> _graphicsSettings;
	UPROPERTY(Transient) TObjectPtr<UScaleBox> _graphicsSettingsScale;
	void VerifyGraphicsSettings(float const deltaSeconds);
	float _graphicsCheckElapsed = 0;
	int32 _graphicsCheckStep = 0;
	UPROPERTY(Transient) TObjectPtr<UTimeOfDaySettingsWidget> _todSettings;
	void UpdateCameraSettingsPanel(float const deltaSeconds);
	UPROPERTY(Transient) TObjectPtr<UCameraSettingsWidget> _cameraSettings;
	UPROPERTY(Transient) TObjectPtr<UScaleBox> _cameraSettingsScale;
	TMap<FString, ESlateVisibility> _cameraHiddenPanels;
	ESlateVisibility _cameraPreviousJoystickVisibility = ESlateVisibility::Visible;
	ESlateVisibility _cameraPreviousStyleVisibility = ESlateVisibility::Visible;
	bool _cameraSettingsExpanded = false;
	float _cameraSettingsProgress = 0;
	void SetLookStyleLabel(FString const& value, FLinearColor const& tint);
    void SelectNextCameraPreset();
	UFUNCTION(BlueprintCallable, Category="검증") FString GetHudVerificationState() const;
	bool RouteJoystickForVerification(FString const& phase, FVector2D const offset);
	// 에디터 제작 도구가 초기 배치를 에셋으로 저장할 때 사용한다.
	void BuildDefaultLayout();
private:
    void InitializePresetStatus();
    void UpdatePresetStatus(float const deltaSeconds);
    void VerifyPresetStatus(float const deltaSeconds);
    void VerifyPresetCycle(float const deltaSeconds);
    UPROPERTY(Transient) TObjectPtr<UTextBlock> _cameraPresetStatus;
    float _presetStatusElapsed = 0;
    float _presetStatusCheckElapsed = 0;
    int32 _presetStatusCheckStep = 0;
    bool _presetStatusCheckPassed = true;
    TArray<TSharedPtr<FJsonValue>> _presetStatusChecks;
	void InitializeMaps();
	UPROPERTY() TObjectPtr<URegionMapWidget> _minimap;
	UPROPERTY() TObjectPtr<URegionMapWidget> _worldMap;
	void VerifyWorldMap(float const deltaSeconds);
	FDelegateHandle _mapVerificationTick;
    FDelegateHandle _cameraDragVerificationTick;
    void VerifyCameraDragLocks(float const deltaSeconds);
    float _dragCheckTime=0;
    int32 _dragCheckStep=0;
    bool _dragCheckPassed=true;
    FVector _dragCheckPosition;
    TArray<TSharedPtr<FJsonValue>> _dragChecks;
	float _mapCheckTime=0;
	int32 _mapCheckStep=0;
	int32 _mapEnteredStep=-1;
	bool _mapCheckPassed=true;
	FVector _mapCheckPosition;
	TArray<TSharedPtr<FJsonValue>> _mapChecks;
	void InitializeInputHelp();
	void UpdateInputHelpHud();
	void VerifyInputHelp(float const deltaSeconds);
	UPROPERTY(Transient) TObjectPtr<UInputHelpWidget> _inputHelp;
	UPROPERTY(Transient) TObjectPtr<UTestLevelHUDButton> _inputHelpEntry;
	UPROPERTY(Transient) TObjectPtr<UBorder> _inputModeBadge;
	bool _engineInputMode = false;
	float _inputHelpCheckTime = 0;
	int32 _inputHelpCheckStep = 0;
	FVector _inputHelpCheckLocation = FVector::ZeroVector;
	TSharedPtr<SEditableText> _inputHelpEditor;
	TArray<TSharedPtr<FJsonValue>> _inputHelpChecks;
	void InitializePortraitHud();
	void ApplyLandscapeHudAdjustments();
	void ApplyPortraitHud();
	void RestoreLandscapeHud();
	void UpdatePortraitQuestSummary();
	void PlacePortraitWidget(UWidget& widget, FVector2D const position, FVector2D const size, int32 const order = 0);
	void PlacePortraitPath(FString const& path, FVector2D const position, FVector2D const size, float const fontSize = 0);
	bool HandlePortraitAction(FString const& method);
	bool PortraitBlocksWorld(FVector2D const cursor) const;
	void VerifyPortraitHud(float const deltaSeconds);
	UPROPERTY(Transient) TObjectPtr<UCanvasPanel> _portraitLayer;
	UPROPERTY(Transient) TObjectPtr<UTestLevelHUDAction> _portraitMenuAction;
	UPROPERTY(Transient) TMap<FString, TObjectPtr<UWidget>> _portraitWidgets;
	UPROPERTY(Transient) TMap<TObjectPtr<UWidget>, TObjectPtr<UCanvasPanel>> _portraitParents;
	TMap<TObjectPtr<UWidget>, FPortraitHudSlotState> _portraitSlots;
	UPROPERTY(Transient) TMap<TObjectPtr<UTextBlock>, FSlateFontInfo> _portraitFonts;
	TMap<TObjectPtr<UTextBlock>, FSlateColor> _portraitTextColors;
	UPROPERTY(Transient) TMap<TObjectPtr<UImage>, FSlateBrush> _portraitBrushes;
	TMap<TObjectPtr<UWidget>, FWidgetTransform> _portraitTransforms;
	TMap<TObjectPtr<UWidget>, ESlateVisibility> _portraitVisibility;
	TMap<TObjectPtr<UTextBlock>, bool> _portraitWrapping;
	UPROPERTY(Transient) TArray<TObjectPtr<UWidget>> _portraitInteractive;
	bool _portraitApplied = false;
	FText _portraitQuestTitle;
	bool _portraitMenuOpen = false;
	bool _portraitQuestOpen = false;
	bool _portraitPartyOpen = false;
	bool _portraitChatOpen = false;
	bool _portraitItemsOpen = false;
	float _portraitCheckTime = 0;
	int32 _portraitCheckStep = 0;
	TArray<TSharedPtr<FJsonValue>> _portraitChecks;
	void BindDesignerLayout();
	void BindActions();
	bool _designerLayout = false;
	float _designWidth = 2340;
	float _hudReferenceLongSide = 0;
	FIntPoint _hudPixelSize = FIntPoint::ZeroValue;
	void VerifyHudScale(float const deltaSeconds);
	float _hudScaleCheckTime = 0;
	int32 _hudScaleCheckStep = 0;
	TMap<FString, double> _hudScaleBaseline;
	TArray<TSharedPtr<FJsonValue>> _hudScaleChecks;
	float _hudReferenceElapsed = 1;
	float _portraitSizeRatio = 1;
	FVector2D GetHudCanvasSize(FVector2D const viewport, bool const portrait) const;
	void RefreshQuest();
	UPROPERTY(Transient) TObjectPtr<UTextBlock> _questActionLabel;
	UPROPERTY(Transient) TObjectPtr<UButton> _questActionButton;
	UPROPERTY(Transient) TObjectPtr<UButton> _questRetryButton;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> _questNotice;
	FDelegateHandle _questHandle;
	float _questNoticeTime = 0;
	void UpdateLayout(FVector2D const viewport);
	void UpdateJoystickLayout();
	void HandleApplicationActivation(bool const active);
	bool IsJoystickPointer(FPointerEvent const& event) const;
	void SetShown(FString const& path, bool const shown);
	void SetLabel(FString const& path, FString const& value);
	void ShowPreview(FString const& title);
	void LayoutPopup();
	void UpdateJoystick(FVector2D const screenPosition);
	void ResetJoystick();
	bool StartJoystick(FPointerEvent const& event);
	UPROPERTY(Transient) TObjectPtr<USizeBox> _designSize;
	UPROPERTY(Transient) TObjectPtr<UCanvasPanel> _root;
	UPROPERTY(Transient) TArray<TObjectPtr<UCanvasPanel>> _nodes;
	UPROPERTY(Transient) TMap<FString, TObjectPtr<UCanvasPanel>> _paths;
	UPROPERTY(Transient) TMap<FString, TObjectPtr<UTextBlock>> _labels;
	UPROPERTY(Transient) TMap<FString, TObjectPtr<URichTextBlock>> _richLabels;
	UPROPERTY(Transient) TArray<TObjectPtr<UTestLevelHUDAction>> _actions;
	UPROPERTY(Transient) TObjectPtr<UCanvasPanel> _joystick;
	UPROPERTY(Transient) TObjectPtr<UImage> _joystickHandle;
	UPROPERTY(Transient) TObjectPtr<UCanvasPanel> _styleIndicator;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> _styleLabel;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> _targetMarker;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> _targetHint;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> _targetModeLabel;
	UPROPERTY(Transient) TArray<TObjectPtr<UButton>> _targetButtons;
	UPROPERTY(Transient) TObjectPtr<UBorder> _styleBackground;
	TArray<TSharedPtr<FJsonValue>> _source;
	FVector2D _lastViewport = FVector2D::ZeroVector;
	bool _portrait = false;
	bool _displayModeInitialized = false;
	bool _previousFullscreen = false;
	bool _displayPortrait = false;
	void UpdateDisplayMode();
	void ApplyDisplayMode(bool const portrait, bool const fullscreen);
	void VerifyTOD(float const deltaSeconds);
	void VerifyTODColors(float const deltaSeconds);
	void VerifyWeather(float const deltaSeconds);
    void VerifySnowMovement(float const deltaSeconds);
	void VerifyNightFixtures(float const deltaSeconds);
#if !UE_BUILD_SHIPPING
	FVector _snowMotionPrevious = FVector::ZeroVector;
    FVector _snowMotionDirection = FVector::ZeroVector;
    float _snowMotionYaw = 0;
    TArray<TSharedPtr<FJsonValue>> _snowMotionRecords;
	float _todCheckElapsed = 0;
	int32 _todCheckStep = 0;
	bool _todCheckPassed = true;
	void VerifyWindowModes(float const deltaSeconds);
	float _windowCheckTime = 0;
	int32 _windowCheckStep = 0;
	bool _windowCheckPassed = true;
	bool _fullscreenStartChecked = false;
	void VerifyCameraSettings(float const deltaSeconds);
	void VerifyCameraLibrary(float const deltaSeconds);
	bool VerifyCameraPresetFiles();
	int32 _cameraCheckStep = 0;
	float _cameraCheckTime = 0;
	bool _cameraCheckPassed = true;
	TMap<FName, float> _cameraCheckDefaults;
	float _cameraCheckDistance = 0;
	FVector2D _cameraCheckCursor = FVector2D::ZeroVector;
#endif
	bool _dragging = false;
	int32 _pointerIndex = INDEX_NONE;
	int32 _pointerUser = INDEX_NONE;
	bool _touchPointer = false;
	FVector2D _joystickValue = FVector2D::ZeroVector;
	FDelegateHandle _activationHandle;
	bool _autoBattle = false;
	bool _paused = false;
	UPROPERTY(Transient) TObjectPtr<UButton> _screenshotMenuButton;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> _screenshotNotice;
	float _screenshotNoticeTime = 0;
};
