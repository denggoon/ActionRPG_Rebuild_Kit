#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InputHelpWidget.generated.h"

class UFont;
class UTexture2D;

struct FInputHelpBinding
{
	FKey _key;
	FString _action;
	FString _caption;
	int32 _tab = 0;
};

UCLASS()
class ACTIONRPG_API UInputHelpWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	FSimpleDelegate _closeRequested;
	void RefreshBindings();
	void SelectTab(int32 const tab);
	int32 GetSelectedTab() const { return _tab; }
	bool HasBinding(FKey const key, FString const& action) const;
	FVector2D GetClosePosition() const;
	FVector2D GetTabPosition(int32 const tab) const;
	virtual void NativeOnInitialized() override;
	virtual int32 NativePaint(FPaintArgs const& args, FGeometry const& geometry, FSlateRect const& cullingRect,
		FSlateWindowElementList& elements, int32 layer, FWidgetStyle const& style, bool const enabled) const override;
	virtual FReply NativeOnMouseButtonDown(FGeometry const& geometry, FPointerEvent const& event) override;
	virtual FReply NativeOnTouchStarted(FGeometry const& geometry, FPointerEvent const& event) override;
	virtual FReply NativeOnMouseWheel(FGeometry const& geometry, FPointerEvent const& event) override;
private:
	UPROPERTY(Transient) TObjectPtr<UFont> _font;
	UPROPERTY(Transient) TMap<FName, TObjectPtr<UTexture2D>> _images;
	TArray<FInputHelpBinding> _bindings;
	int32 _tab = 0;
	bool IsPortrait() const;
	FVector2D GetDesignSize() const;
	float GetPanelScale() const;
	FVector2D GetPanelOrigin() const;
	FReply HandlePointer(FGeometry const& geometry, FPointerEvent const& event);
	FString KeysFor(TArray<FString> const& actions) const;
};
