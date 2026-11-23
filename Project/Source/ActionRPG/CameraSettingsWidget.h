#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CameraSetting.h"
#include "CameraNamedPresets.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableTextBox.h"
#include "CameraSettingsWidget.generated.h"

class UButton;
class USlider;
class USpinBox;
class UCheckBox;
class UTextBlock;
class UBorder;
class UEditableTextBox;
class ATestLevelCharacter;
class UCameraSettingsWidget;

UCLASS()
class ACTIONRPG_API UCameraChoiceBox : public UComboBoxString
{
	GENERATED_BODY()
public:
	UCameraChoiceBox();
	void SetListOpen(bool const open);
};

UCLASS()
class ACTIONRPG_API UCameraSettingBinding : public UObject
{
	GENERATED_BODY()
public:
	FCameraSetting _setting;
	UPROPERTY() TObjectPtr<UCameraSettingsWidget> _owner;
	UPROPERTY() TObjectPtr<USlider> _slider;
	UPROPERTY() TObjectPtr<USpinBox> _number;
	UFUNCTION() void SliderChanged(float const value);
	UFUNCTION() void NumberChanged(float const value);
	UFUNCTION() void ChoiceChanged(FString const selected, ESelectInfo::Type const type);
	UPROPERTY() TObjectPtr<UComboBoxString> _choice;
	UPROPERTY() TObjectPtr<UCheckBox> _toggle;
	UFUNCTION() void ToggleChanged(bool const checked);
	void Refresh();
	FVector2D ValueRange() const;
	bool _refreshing = false;
};

UCLASS()
class ACTIONRPG_API UCameraSettingsWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(FGeometry const& geometry, float const deltaSeconds) override;
	void BuildDefaultLayout();
	static bool AddSettingDescriptions(UWidgetTree& tree);
	static bool AddFileControls(UWidgetTree& tree);
	bool ExportSettings(FString const& path, FString& error);
	bool ImportSettings(FString const& path, FString& error);
	void RefreshValues();
	void EditSetting(FName const id, float const value);
	UFUNCTION() void SelectDefault();
	UFUNCTION() void SelectCandidate();
	UFUNCTION() void Undo();
	bool VerifyReview();
	bool VerifyNamedPresets();
    bool VerifyDragLocks();
	bool SelectNamedPreset(int32 const index, FString& error);
    bool SelectNextPreset(FString& error);
	bool CommitNamedPreset(FName const action, FString const& name, FString& error);
	bool IsViewingDefaults() const { return _viewingDefaults; }
    FString GetPresetStatusLabel() const;
	void SetExpanded(bool const expanded);
	TObjectPtr<ATestLevelCharacter> GetCharacter() const;
	FSimpleDelegate _toggleRequested;
	static constexpr float _panelWidth = 540;
	static constexpr float _handleWidth = 44;
private:
	UFUNCTION() void Toggle();
	UFUNCTION() void Reset();
	UFUNCTION() void Export();
	UFUNCTION() void Import();
	void SetFileStatus(FString const& message, bool const failed = false);
	void BuildPresetControls();
	void InitializeNamedPresets();
	void RefreshPresetControls();
	void RememberPresetDraft();
	void RememberPresetUndo();
	void OpenPresetPopup(FName const action);
	void ClosePresetPopup();
	UFUNCTION() void PresetChanged(FString const selected, ESelectInfo::Type const type);
	UFUNCTION() void SaveNamedPreset();
	UFUNCTION() void OverwriteNamedPreset();
	UFUNCTION() void RenameNamedPreset();
	UFUNCTION() void DeleteNamedPreset();
	UFUNCTION() void AcceptPresetPopup();
	UFUNCTION() void CancelPresetPopup();
	UFUNCTION() void PresetNameCommitted(FText const& text, ETextCommit::Type const type);
	UPROPERTY() TObjectPtr<UCameraChoiceBox> _presetChoice;
	UPROPERTY() TObjectPtr<UBorder> _presetPopup;
	UPROPERTY() TObjectPtr<UEditableTextBox> _presetName;
	UPROPERTY() TObjectPtr<UTextBlock> _presetPopupTitle;
	UPROPERTY() TObjectPtr<UTextBlock> _presetPopupError;
	TArray<FCameraNamedPreset> _namedPresets;
	TArray<FCameraNamedPreset> _undoNamedPresets;
	FString _presetPath;
	FName _presetAction;
	int32 _selectedPreset = 0;
	int32 _undoSelectedPreset = 0;
	bool _refreshingPresets = false;
	bool _namedPresetsReady = false;
	bool _hasPresetUndo = false;
	UPROPERTY() TArray<TObjectPtr<UCameraSettingBinding>> _bindings;
	UPROPERTY() TObjectPtr<UTextBlock> _arrow;
	UPROPERTY() TObjectPtr<UTextBlock> _fileStatus;
	TMap<FName, float> _candidate;
	TMap<FName, float> _undoCandidate;
	bool _hasUndo = false;
	bool _viewingDefaults = false;
	bool _undoViewDefaults = false;
	float _refreshTime = 0;
	bool _expanded = false;
};
