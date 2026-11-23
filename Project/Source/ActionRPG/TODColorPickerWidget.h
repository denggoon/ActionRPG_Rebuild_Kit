#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TODColorPickerWidget.generated.h"

class UTimeOfDaySettingsWidget;
class UTODColorSurface;
class UEditableTextBox;
class UTextBlock;
class UBorder;
class USpinBox;
class UButton;
class USlider;
class UCanvasPanelSlot;

UCLASS()
class ACTIONRPG_API UTODColorPickerWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(FGeometry const& geometry, float const deltaSeconds) override;
	virtual FReply NativeOnPreviewKeyDown(FGeometry const& geometry, FKeyEvent const& event) override;
	virtual FReply NativeOnKeyDown(FGeometry const& geometry, FKeyEvent const& event) override;
	virtual FReply NativeOnMouseButtonDown(FGeometry const& geometry, FPointerEvent const& event) override;
	virtual FReply NativeOnMouseWheel(FGeometry const& geometry, FPointerEvent const& event) override;
	void InitializeColor(UTimeOfDaySettingsWidget& owner, FString const& title, FLinearColor const& color, float const gain, FString const& description);
	void SelectHSV(float const hue, float const saturation, float const value);
	bool SetHex(FString const& text);
	void Finish(bool const accept);
	FBox2D GetPopupBounds() const;
	FLinearColor GetColor() const { return _color; }
	float GetGain() const { return _gain; }
	UPROPERTY() TObjectPtr<UTimeOfDaySettingsWidget> _owner;
private:
	void Refresh(bool const updateHex = true);
	void Preview();
	UFUNCTION() void RedChanged(float const value);
	UFUNCTION() void GreenChanged(float const value);
	UFUNCTION() void BlueChanged(float const value);
	UFUNCTION() void GainChanged(float const value);
	UFUNCTION() void HexChanged(FText const& text);
	UFUNCTION() void Accept();
	UFUNCTION() void Cancel();
	UPROPERTY() TObjectPtr<UTODColorSurface> _square;
	UPROPERTY() TObjectPtr<UTODColorSurface> _hue;
	UPROPERTY() TObjectPtr<UEditableTextBox> _hex;
	UPROPERTY() TObjectPtr<UTextBlock> _title;
	UPROPERTY() TObjectPtr<UTextBlock> _targetDescription;
	UPROPERTY() TObjectPtr<UTextBlock> _error;
	UPROPERTY() TObjectPtr<UBorder> _before;
	UPROPERTY() TObjectPtr<UBorder> _after;
	UPROPERTY() TObjectPtr<UButton> _apply;
	UPROPERTY() TObjectPtr<USlider> _gainSlider;
	UPROPERTY() TArray<TObjectPtr<USpinBox>> _numbers;
	UPROPERTY() TObjectPtr<UCanvasPanelSlot> _slot;
	FLinearColor _color = FLinearColor::White;
	float _gain = 1;
	float _selectedHue = 0;
	bool _syncing = false;
	bool _valid = true;
	bool _finished = false;
};
