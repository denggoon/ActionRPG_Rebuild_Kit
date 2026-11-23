#include "TestLevelHUDWidget.h"
#include "CameraSettingsWidget.h"
#include "GraphicsSettingsComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Engine/Font.h"
#include "GameFramework/Pawn.h"

void UTestLevelHUDWidget::ShowAppearanceNotice(FString const& message)
{
	ShowScreenshotNotice(message);
	if (IsValid(_styleIndicator) && IsValid(_screenshotNotice))
	{
		auto const geometry = _styleIndicator->GetCachedGeometry();
		auto const bottom = _root->GetCachedGeometry().AbsoluteToLocal(
			geometry.LocalToAbsolute(FVector2D(0, geometry.GetLocalSize().Y))).Y;
		auto const slot = CastChecked<UCanvasPanelSlot>(_screenshotNotice->Slot);
		slot->SetPosition(FVector2D(0, bottom + 8));
	}
	_screenshotNoticeTime = 2.0F;
}

void UTestLevelHUDWidget::SelectNextCameraPreset()
{
    if (IsValid(_cameraSettings))
    {
        FString error;
        if (_cameraSettings->SelectNextPreset(error))
        {
            UpdatePresetStatus(1);
        }
    }
}

void UTestLevelHUDWidget::InitializePresetStatus()
{
    _styleLabel->RemoveFromParent();
    _styleBackground->SetBrush(FSlateRoundedBoxBrush(FLinearColor(.012F,.024F,.043F,.92F),8.0F,FLinearColor(.72F,.54F,.16F,.8F),1.0F));
    _styleBackground->SetBrushColor(FLinearColor::White);
    _styleBackground->SetPadding(FMargin(0));
    _styleBackground->SetVerticalAlignment(VAlign_Fill);
    _styleIndicator->SetVisibility(ESlateVisibility::HitTestInvisible);
    _styleIndicator->SetClipping(EWidgetClipping::ClipToBounds);
    TObjectPtr<UCanvasPanel> const body=WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),TEXT("PresetStatusBody"));
    _styleBackground->SetContent(body);
    TObjectPtr<UFont> const font=LoadObject<UFont>(nullptr,TEXT("/Game/UI/Fonts/F_NanumGothic.F_NanumGothic"));
    auto const add=[&](FName const name,FString const& value,bool const category)
    {
        TObjectPtr<UTextBlock> const text=WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),name);
        text->SetText(FText::FromString(value));
        text->SetFont(FSlateFontInfo(font,16));
        text->SetColorAndOpacity(category ? FLinearColor(.91F,.74F,.32F) : FLinearColor(.93F,.91F,.84F));
        text->SetAutoWrapText(false);
        text->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
        body->AddChildToCanvas(text);
        return text;
    };
    add(TEXT("ArtPresetCaption"),TEXT("아트풍"),true);
    add(TEXT("CameraPresetCaption"),TEXT("카메라"),true);
    _cameraPresetStatus=add(TEXT("CameraPresetStatus"),TEXT("기본 카메라"),false);
    body->AddChildToCanvas(_styleLabel);
    _styleLabel->SetFont(FSlateFontInfo(font,16));
    _styleLabel->SetJustification(ETextJustify::Left);
    _styleLabel->SetAutoWrapText(false);
    _styleLabel->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    _styleLabel->SetColorAndOpacity(FLinearColor(.93F,.91F,.84F));
    auto const slot=CastChecked<UCanvasPanelSlot>(_styleIndicator->Slot);
    slot->SetAnchors(FAnchors(.5F,0));
    slot->SetAlignment(FVector2D(.5F,0));
    slot->SetPosition(FVector2D(0,110));
    slot->SetZOrder(50);
    slot->SetSize(FVector2D(560,70));
}

void UTestLevelHUDWidget::UpdatePresetStatus(float const deltaSeconds)
{
    _presetStatusElapsed+=deltaSeconds;
    if (_presetStatusElapsed<.1F || !IsValid(_cameraPresetStatus))
    {
        return;
    }
    _presetStatusElapsed=0;
    auto const setText=[](UTextBlock& text,FString const& value)
    {
        if (text.GetText().ToString()!=value)
        {
            text.SetText(FText::FromString(value));
        }
    };
    if (IsValid(GetOwningPlayerPawn()))
    {
        TObjectPtr<UGraphicsSettingsComponent> const graphics=GetOwningPlayerPawn()->FindComponentByClass<UGraphicsSettingsComponent>();
        if (IsValid(graphics) && graphics->IsReady())
        {
            auto const names=graphics->GetPresetNames();
            auto const index=graphics->GetSelectedPreset();
            if (names.IsValidIndex(index))
            {
                setText(*_styleLabel,names[index]+(graphics->IsModified() ? TEXT(" · 조정됨") : TEXT("")));
            }
        }
    }
    if (IsValid(_cameraSettings))
    {
        setText(*_cameraPresetStatus,_cameraSettings->GetPresetStatusLabel());
    }
    auto const slot=CastChecked<UCanvasPanelSlot>(_styleIndicator->Slot);
    if (!_portraitApplied && _paths.Contains(TEXT("CurrencyBar")))
    {
        auto const currency=_paths[TEXT("CurrencyBar")]->GetCachedGeometry();
        auto const size=currency.GetLocalSize();
        if (size.X>0 && size.Y>0)
        {
            auto const root=_root->GetCachedGeometry();
            auto const start=root.AbsoluteToLocal(currency.LocalToAbsolute(FVector2D(0,size.Y)));
            auto const end=root.AbsoluteToLocal(currency.LocalToAbsolute(size));
            slot->SetAnchors(FAnchors(0,0));
            slot->SetAlignment(FVector2D::ZeroVector);
            slot->SetPosition(start+FVector2D(0,10));
            slot->SetSize(FVector2D(end.X-start.X,70));
        }
    }
    // 값이 긴 경우 줄바꿈으로 패널을 키우지 않고 한 줄 말줄임으로 표시한다.
    auto const size=slot->GetSize();
    if (IsValid(_inputModeBadge))
    {
        auto const badge=CastChecked<UCanvasPanelSlot>(_inputModeBadge->Slot);
        auto const geometry=_styleIndicator->GetCachedGeometry();
        auto const root=_root->GetCachedGeometry();
        auto const start=root.AbsoluteToLocal(geometry.LocalToAbsolute(FVector2D(0,geometry.GetLocalSize().Y)));
        auto const end=root.AbsoluteToLocal(geometry.LocalToAbsolute(geometry.GetLocalSize()));
        badge->SetAnchors(FAnchors(0,0));
        badge->SetAlignment(FVector2D::ZeroVector);
        badge->SetPosition(start+FVector2D(0,8));
        badge->SetSize(FVector2D(FMath::Min(FMath::Max(1.0,end.X-start.X),300.0),38));
    }
    for (int32 row=0;row<2;++row)
    {
        auto const caption=WidgetTree->FindWidget(row==0 ? TEXT("ArtPresetCaption") : TEXT("CameraPresetCaption"));
        TObjectPtr<UWidget> const value=row==0 ? _styleLabel : _cameraPresetStatus;
        auto const y=size.Y*(row==0 ? .10 : .52);
        auto const categorySlot=CastChecked<UCanvasPanelSlot>(caption->Slot);
        categorySlot->SetPosition(FVector2D(20,y));
        categorySlot->SetSize(FVector2D(70,26));
        auto const valueSlot=CastChecked<UCanvasPanelSlot>(value->Slot);
        valueSlot->SetPosition(FVector2D(100,y));
        valueSlot->SetSize(FVector2D(FMath::Max(1.0,size.X-116),26));
    }
}
