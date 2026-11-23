#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TimeOfDaySettingsWidget.generated.h"

class ATimeOfDayController;
class UTimeOfDaySettingsWidget;
class UButton;
class USpinBox;
class USlider;
class UTextBlock;
class UVerticalBox;
class UWidgetSwitcher;
class UCheckBox;
class UBorder;
class UTODColorPickerWidget;
class UWadingSettingsBinding;

UCLASS()
class ACTIONRPG_API UTODControlBinding : public UObject
{
	GENERATED_BODY()
public:
	UPROPERTY() TObjectPtr<UTimeOfDaySettingsWidget> _owner;
	UPROPERTY() TObjectPtr<USpinBox> _number;
	UPROPERTY() TObjectPtr<USlider> _slider;
	UPROPERTY() TObjectPtr<UCheckBox> _toggle;
	FName _id;
	float _displayedValue = 0;
	UFUNCTION() void Click();
	UFUNCTION() void NumberChanged(float const value);
	UFUNCTION() void SliderChanged(float const value);
	UFUNCTION() void ToggleChanged(bool const checked);
};

UCLASS()
class ACTIONRPG_API UTimeOfDaySettingsWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(FGeometry const& geometry, float const deltaSeconds) override;
	void SetController(ATimeOfDayController& controller);
	void Execute(FName const action);
	void Edit(FName const id, float const value);
	void Refresh();
	void OpenColor(FName const id);
	void PreviewColor(FLinearColor const& color, float const gain);
	void FinishColor(bool const accept);
	bool ImportPreset(FString const& path, FString& error);
	bool ExportPreset(FString const& path, FString& error) const;
	bool Verify();
	bool VerifyColors();
	bool VerifyWeatherSettings();
	TObjectPtr<UTODColorPickerWidget> GetColorPicker() const { return _colorPicker; }
	FSimpleDelegate _closeRequested;
	static constexpr float _panelWidth = 520;
private:
    void AddWadingSettings(UVerticalBox& parent);
    UPROPERTY() TObjectPtr<UWadingSettingsBinding> _wadingBinding;
	void AddColorSettings(UVerticalBox& parent);
	void RefreshColors();
	void AddButton(UVerticalBox& parent, FName const id, FString const& label);
	void AddSetting(UVerticalBox& parent, FName const id, FString const& label, float const minimum, float const maximum, float const step);
	void Status(FString const& text);
	UFUNCTION() void LockChanged(bool const checked);
	UPROPERTY() TObjectPtr<ATimeOfDayController> _controller;
	UPROPERTY() TArray<TObjectPtr<UTODControlBinding>> _bindings;
	UPROPERTY() TObjectPtr<UTextBlock> _clockLabel;
	UPROPERTY() TObjectPtr<UTextBlock> _selectionLabel;
	UPROPERTY() TObjectPtr<UTextBlock> _diagnostics;
	UPROPERTY() TObjectPtr<UTextBlock> _status;
	UPROPERTY() TObjectPtr<UWidgetSwitcher> _pages;
	UPROPERTY() TObjectPtr<UCheckBox> _lock;
	UPROPERTY() TObjectPtr<UButton> _defaultButton;
	UPROPERTY() TObjectPtr<UButton> _candidateButton;
	UPROPERTY() TObjectPtr<UTODColorPickerWidget> _colorPicker;
	UPROPERTY() TMap<FName, TObjectPtr<UBorder>> _colorSwatches;
	UPROPERTY() TMap<FName, TObjectPtr<UTextBlock>> _colorLabels;
	TMap<FName, float> _colorOriginalActive;
	TMap<FName, float> _colorOriginalCandidate;
	bool _colorOriginalDefault = false;
	FName _colorPhase = TEXT("Dusk");
	FName _editingColor;
	TMap<FName, float> _candidate;
	TMap<FName, float> _undo;
	bool _undoDefault = false;
	bool _defaultSelected = false;
	bool _refreshing = false;
	float _refreshElapsed = 0;
};
