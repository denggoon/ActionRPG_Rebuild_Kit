#include "TimeOfDaySettingsWidget.h"
#include "TimeOfDayController.h"
#include "TimeOfDayProfile.h"
#include "TODColorPickerWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Engine/Font.h"

namespace
{
	TObjectPtr<UTextBlock> ColorLabel(UWidgetTree& tree, FString const& text, int32 const size = 15)
	{
		TObjectPtr<UTextBlock> const label = tree.ConstructWidget<UTextBlock>();
		TObjectPtr<UFont> const font = LoadObject<UFont>(nullptr, TEXT("/Game/UI/Fonts/F_NanumGothic.F_NanumGothic"));
		label->SetFont(FSlateFontInfo(font, size));
		label->SetText(FText::FromString(text));
		label->SetColorAndOpacity(FLinearColor(.92F, .89F, .8F));
		return label;
	}
}

void UTimeOfDaySettingsWidget::AddColorSettings(UVerticalBox& parent)
{
	parent.AddChildToVerticalBox(ColorLabel(*WidgetTree, TEXT("새벽·노을 색상"), 18))->SetPadding(FMargin(0, 10, 0, 8));
	parent.AddChildToVerticalBox(ColorLabel(*WidgetTree, TEXT("색상칸을 눌러 색과 밝기를 편집합니다."), 12));
	TObjectPtr<UHorizontalBox> const tabs = WidgetTree->ConstructWidget<UHorizontalBox>();
	parent.AddChildToVerticalBox(tabs)->SetPadding(FMargin(0, 6));
	for (auto const& pair : TArray<TPair<FName, FString>>{{TEXT("DawnColors"), TEXT("새벽")}, {TEXT("DuskColors"), TEXT("노을")}})
	{
		TObjectPtr<UVerticalBox> const column = WidgetTree->ConstructWidget<UVerticalBox>();
		tabs->AddChildToHorizontalBox(column)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		AddButton(*column, pair.Key, pair.Value);
	}
	AddButton(parent, TEXT("ColorTimePreview"), TEXT("선택한 시간대 미리보기"));
	for (auto const& color : GetTODColors())
	{
		TObjectPtr<UButton> const button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), FName(*(TEXT("ColorEdit") + color._id.ToString())));
		button->SetBackgroundColor(FLinearColor(.03F, .055F, .085F));
		auto style = button->GetStyle();
		style.NormalPadding = FMargin(8, 8);
		style.PressedPadding = style.NormalPadding;
		button->SetStyle(style);
		TObjectPtr<UHorizontalBox> const row = WidgetTree->ConstructWidget<UHorizontalBox>();
		TObjectPtr<UVerticalBox> const content = WidgetTree->ConstructWidget<UVerticalBox>();
		button->SetContent(content);
		CastChecked<UButtonSlot>(content->Slot)->SetHorizontalAlignment(HAlign_Fill);
		content->AddChildToVerticalBox(row);
		TObjectPtr<UTextBlock> const description = ColorLabel(*WidgetTree, color._description, 12);
		description->SetColorAndOpacity(FLinearColor(.72F, .77F, .82F));
		description->SetAutoWrapText(false);
		description->SetVisibility(ESlateVisibility::HitTestInvisible);
		TObjectPtr<UScaleBox> const fit = WidgetTree->ConstructWidget<UScaleBox>();
		fit->SetStretch(EStretch::ScaleToFit);
		fit->SetStretchDirection(EStretchDirection::DownOnly);
		TObjectPtr<UScaleBoxSlot> const descriptionSlot = CastChecked<UScaleBoxSlot>(fit->AddChild(description));
		descriptionSlot->SetHorizontalAlignment(HAlign_Left);
		content->AddChildToVerticalBox(fit)->SetPadding(FMargin(0, 5, 0, 0));
		row->AddChildToHorizontalBox(ColorLabel(*WidgetTree, color._label))->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		TObjectPtr<UBorder> const swatch = WidgetTree->ConstructWidget<UBorder>();
		swatch->SetPadding(FMargin(22, 10));
		row->AddChildToHorizontalBox(swatch)->SetPadding(FMargin(6, 0, 14, 0));
		TObjectPtr<UTextBlock> const hex = ColorLabel(*WidgetTree, TEXT(""), 13);
		row->AddChildToHorizontalBox(hex)->SetVerticalAlignment(VAlign_Center);
		_colorSwatches.Add(color._id, swatch);
		_colorLabels.Add(color._id, hex);
		parent.AddChildToVerticalBox(button)->SetPadding(FMargin(0, 2));
		TObjectPtr<UTODControlBinding> const binding = NewObject<UTODControlBinding>(this);
		binding->_owner = this;
		binding->_id = button->GetFName();
		button->OnClicked.AddDynamic(binding, &UTODControlBinding::Click);
		_bindings.Add(binding);
	}
}

void UTimeOfDaySettingsWidget::RefreshColors()
{
	if (!IsValid(_controller))
	{
		return;
	}
	for (auto const& color : GetTODColors())
	{
		auto const key = TODColorKey(color._id, _colorPhase);
		auto const source = GetTODColorBase(_controller->GetSettings(), key);
		auto const rgb = source.ToFColorSRGB();
		_colorSwatches[color._id]->SetBrushColor(source);
		_colorLabels[color._id]->SetText(FText::FromString(FString::Printf(TEXT("#%02X%02X%02X  ›"), rgb.R, rgb.G, rgb.B)));
	}
	for (auto const& pair : TArray<TPair<FName, FName>>{{TEXT("DawnColors"), TEXT("Dawn")}, {TEXT("DuskColors"), TEXT("Dusk")}})
	{
		TObjectPtr<UButton> const button = CastChecked<UButton>(WidgetTree->FindWidget(pair.Key));
		button->SetBackgroundColor(_colorPhase == pair.Value ? FLinearColor(.65F, .46F, .12F) : FLinearColor(.05F, .1F, .16F));
	}
}

void UTimeOfDaySettingsWidget::OpenColor(FName const id)
{
	for (auto const& color : GetTODColors())
	{
		if (color._id != id)
		{
			continue;
		}
		_colorOriginalActive = _controller->GetSettings();
		_colorOriginalCandidate = _candidate;
		_colorOriginalDefault = _defaultSelected;
		_editingColor = TODColorKey(id, _colorPhase);
		_colorPicker = CreateWidget<UTODColorPickerWidget>(GetOwningPlayer());
		_colorPicker->InitializeColor(*this, (_colorPhase == TEXT("Dawn") ? FString(TEXT("새벽 · ")) : FString(TEXT("노을 · "))) + color._label + TEXT(" 색상"),
			GetTODColorBase(_colorOriginalActive, _editingColor), _colorOriginalActive[TODColorChannel(_editingColor, 'I')], color._description);
		_colorPicker->AddToViewport(250);
		_colorPicker->SetKeyboardFocus();
		return;
	}
}

void UTimeOfDaySettingsWidget::PreviewColor(FLinearColor const& color, float const gain)
{
	auto values = _controller->GetSettings();
	SetTODColor(values, _editingColor, color, gain);
	FString error;
	if (_controller->ApplySettings(values, error))
	{
		_candidate = MoveTemp(values);
		_defaultSelected = false;
		Refresh();
	}
}

void UTimeOfDaySettingsWidget::FinishColor(bool const accept)
{
	if (!accept)
	{
		FString error;
		_controller->ApplySettings(_colorOriginalActive, error);
		_candidate = _colorOriginalCandidate;
		_defaultSelected = _colorOriginalDefault;
	}
	_colorPicker = nullptr;
	_colorOriginalActive.Reset();
	_colorOriginalCandidate.Reset();
	Refresh();
	Status(accept ? TEXT("색상을 적용했습니다. 현재 A/B 선택의 설정에 포함됩니다.") : TEXT("색상 편집 전 상태를 복구했습니다."));
}
