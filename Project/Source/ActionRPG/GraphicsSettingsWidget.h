#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/ComboBoxString.h"
#include "GraphicsSettingsWidget.generated.h"

class UGraphicsSettingsComponent;
class UGraphicsSettingsWidget;
class UWorldTimeSubsystem;
class UTextBlock;
class UVerticalBox;
class USpinBox;
class USlider;
class UCheckBox;
class UWidgetSwitcher;
class UBorder;
class UEditableTextBox;

UCLASS()
class ACTIONRPG_API UGraphicsControlBinding : public UObject
{
	GENERATED_BODY()
public:
	UPROPERTY() TObjectPtr<UGraphicsSettingsWidget> _owner;
	UPROPERTY() TObjectPtr<USpinBox> _number;
	UPROPERTY() TObjectPtr<USlider> _slider;
	UPROPERTY() TObjectPtr<UCheckBox> _toggle;
	UPROPERTY() TObjectPtr<UComboBoxString> _choice;
	FName _id;
	UFUNCTION() void Click();
	UFUNCTION() void Changed(float const value);
	UFUNCTION() void Toggled(bool const checked);
	UFUNCTION() void Selected(FString const selected, ESelectInfo::Type const type);
};

UCLASS()
class ACTIONRPG_API UGraphicsSettingsWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(FGeometry const& geometry, float const deltaSeconds) override;
	virtual void NativeDestruct() override;
	void SetComponent(UGraphicsSettingsComponent& component);
	void Execute(FName const action);
	void Edit(FName const id, float const value);
	void Refresh();
	void BeginReview();
	void EndReview();
	FSimpleDelegate _closeRequested;
	static constexpr float _panelWidth = 500;
private:
	void AddButton(UVerticalBox& parent, FName const id, FString const& text);
	void AddSetting(UVerticalBox& parent, FName const id);
	void Status(FString const& text);
	void OpenPresetPopup(FName const action);
	UFUNCTION() void StyleChanged(FString const selected, ESelectInfo::Type const type);
	UFUNCTION() void LockChanged(bool const checked);
	UPROPERTY() TObjectPtr<UGraphicsSettingsComponent> _component;
	UPROPERTY() TObjectPtr<UComboBoxString> _style;
	UPROPERTY() TObjectPtr<UTextBlock> _selection;
	UPROPERTY() TObjectPtr<UTextBlock> _status;
	UPROPERTY() TObjectPtr<UWidgetSwitcher> _pages;
	UPROPERTY() TObjectPtr<UCheckBox> _lock;
	UPROPERTY() TObjectPtr<UWorldTimeSubsystem> _clock;
	UPROPERTY() TArray<TObjectPtr<UGraphicsControlBinding>> _bindings;
	UPROPERTY() TObjectPtr<UBorder> _popup;
	UPROPERTY() TObjectPtr<UBorder> _panel;
	UPROPERTY() TObjectPtr<UEditableTextBox> _presetName;
	UPROPERTY() TObjectPtr<UTextBlock> _popupTitle;
	UPROPERTY() TObjectPtr<UTextBlock> _popupError;
	FName _popupAction;
	bool _refreshing = false;
	bool _reviewing = false;
	bool _previousPaused = false;
	float _elapsed = 0;
};
