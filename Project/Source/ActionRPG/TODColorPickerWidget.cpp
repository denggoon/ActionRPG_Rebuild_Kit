#include "TODColorPickerWidget.h"
#include "TODColorSurface.h"
#include "TimeOfDaySettingsWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/SpinBox.h"
#include "Components/Slider.h"
#include "Components/EditableTextBox.h"
#include "Engine/Font.h"
#include "Input/Reply.h"

namespace
{
	FSlateFontInfo PickerFont(int32 const size)
	{
		TObjectPtr<UFont> const font = LoadObject<UFont>(nullptr, TEXT("/Game/UI/Fonts/F_NanumGothic.F_NanumGothic"));
		return FSlateFontInfo(font, size);
	}
	TObjectPtr<UTextBlock> PickerText(UWidgetTree& tree, FString const& text, int32 const size = 15)
	{
		TObjectPtr<UTextBlock> const label = tree.ConstructWidget<UTextBlock>();
		label->SetText(FText::FromString(text));
		label->SetFont(PickerFont(size));
		label->SetColorAndOpacity(FLinearColor(.92F, .89F, .8F));
		return label;
	}
}

void UTODColorPickerWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	TObjectPtr<UCanvasPanel> const canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = canvas;
	// 투명한 바깥 영역도 입력을 받아 월드나 뒤쪽 설정이 눌리지 않게 한다.
	TObjectPtr<UButton> const dismiss = WidgetTree->ConstructWidget<UButton>();
	dismiss->SetBackgroundColor(FLinearColor::Transparent);
	auto dismissStyle = dismiss->GetStyle();
	dismissStyle.Normal.TintColor = FLinearColor::Transparent;
	dismissStyle.Hovered.TintColor = FLinearColor::Transparent;
	dismissStyle.Pressed.TintColor = FLinearColor::Transparent;
	dismiss->SetStyle(dismissStyle);
	dismiss->OnClicked.AddDynamic(this, &UTODColorPickerWidget::Cancel);
	TObjectPtr<UCanvasPanelSlot> const dismissSlot = canvas->AddChildToCanvas(dismiss);
	dismissSlot->SetAnchors(FAnchors(0, 0, 1, 1));
	dismissSlot->SetOffsets(FMargin(0));
	TObjectPtr<UScaleBox> const fit = WidgetTree->ConstructWidget<UScaleBox>();
	fit->SetStretch(EStretch::ScaleToFit);
	fit->SetStretchDirection(EStretchDirection::DownOnly);
	_slot = canvas->AddChildToCanvas(fit);
	TObjectPtr<USizeBox> const size = WidgetTree->ConstructWidget<USizeBox>();
	size->SetWidthOverride(500);
	size->SetHeightOverride(700);
	fit->AddChild(size);
	TObjectPtr<UBorder> const border = WidgetTree->ConstructWidget<UBorder>();
	border->SetBrushColor(FLinearColor(.75F, .55F, .16F));
	border->SetPadding(FMargin(1));
	size->AddChild(border);
	TObjectPtr<UBorder> const inner = WidgetTree->ConstructWidget<UBorder>();
	inner->SetBrushColor(FLinearColor(.012F, .022F, .04F));
	inner->SetPadding(FMargin(22));
	border->SetContent(inner);
	TObjectPtr<UVerticalBox> const body = WidgetTree->ConstructWidget<UVerticalBox>();
	inner->SetContent(body);
	_title = PickerText(*WidgetTree, TEXT("색상 편집"), 21);
	TObjectPtr<UHorizontalBox> const heading = WidgetTree->ConstructWidget<UHorizontalBox>();
	body->AddChildToVerticalBox(heading)->SetPadding(FMargin(0, 0, 0, 12));
	heading->AddChildToHorizontalBox(_title)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TObjectPtr<UButton> const close = WidgetTree->ConstructWidget<UButton>();
	close->SetContent(PickerText(*WidgetTree, TEXT("×"), 20));
	close->SetBackgroundColor(FLinearColor(.05F, .1F, .16F));
	close->OnClicked.AddDynamic(this, &UTODColorPickerWidget::Cancel);
	heading->AddChildToHorizontalBox(close);
	auto const addExplanation = [&](FString const& text)
	{
		TObjectPtr<UTextBlock> const label = PickerText(*WidgetTree, text, 12);
		label->SetColorAndOpacity(FLinearColor(.72F, .77F, .82F));
		label->SetAutoWrapText(false);
		label->SetVisibility(ESlateVisibility::HitTestInvisible);
		TObjectPtr<UScaleBox> const line = WidgetTree->ConstructWidget<UScaleBox>();
		line->SetStretch(EStretch::ScaleToFit);
		line->SetStretchDirection(EStretchDirection::DownOnly);
		TObjectPtr<UScaleBoxSlot> const slot = CastChecked<UScaleBoxSlot>(line->AddChild(label));
		slot->SetHorizontalAlignment(HAlign_Left);
		body->AddChildToVerticalBox(line)->SetPadding(FMargin(0, 0, 0, 8));
		return label;
	};
	_targetDescription = addExplanation(TEXT(""));
	addExplanation(TEXT("현재 시각의 게임 화면에 미리 반영됩니다."));
	TObjectPtr<UHorizontalBox> const colors = WidgetTree->ConstructWidget<UHorizontalBox>();
	body->AddChildToVerticalBox(colors)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	_square = WidgetTree->ConstructWidget<UTODColorSurface>(UTODColorSurface::StaticClass(), TEXT("ColorSquare"));
	_square->_changed.BindUObject(this, &UTODColorPickerWidget::SelectHSV);
	colors->AddChildToHorizontalBox(_square)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TObjectPtr<USizeBox> const hueSize = WidgetTree->ConstructWidget<USizeBox>();
	hueSize->SetWidthOverride(26);
	_hue = WidgetTree->ConstructWidget<UTODColorSurface>(UTODColorSurface::StaticClass(), TEXT("HueStrip"));
	_hue->_hueStrip = true;
	_hue->_changed.BindUObject(this, &UTODColorPickerWidget::SelectHSV);
	hueSize->AddChild(_hue);
	colors->AddChildToHorizontalBox(hueSize)->SetPadding(FMargin(16, 0, 0, 0));
	TObjectPtr<UHorizontalBox> const swatches = WidgetTree->ConstructWidget<UHorizontalBox>();
	addExplanation(TEXT("오른쪽 띠는 색상, 사각형은 채도와 밝기를 고릅니다."));
	body->AddChildToVerticalBox(swatches)->SetPadding(FMargin(0, 16, 0, 10));
	for (int32 index = 0; index < 2; ++index)
	{
		TObjectPtr<UVerticalBox> const column = WidgetTree->ConstructWidget<UVerticalBox>();
		swatches->AddChildToHorizontalBox(column)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		column->AddChildToVerticalBox(PickerText(*WidgetTree, index == 0 ? TEXT("변경 전") : TEXT("변경 후"), 13));
		TObjectPtr<UBorder> const swatch = WidgetTree->ConstructWidget<UBorder>();
		swatch->SetPadding(FMargin(0, 18));
		column->AddChildToVerticalBox(swatch)->SetPadding(FMargin(0, 6, 12, 0));
		if (index == 0)
		{
			_before = swatch;
		}
		else
		{
			_after = swatch;
		}
	}
	TObjectPtr<UHorizontalBox> const rgb = WidgetTree->ConstructWidget<UHorizontalBox>();
	body->AddChildToVerticalBox(rgb)->SetPadding(FMargin(0, 5, 0, 12));
	for (int32 index = 0; index < 4; ++index)
	{
		TObjectPtr<USpinBox> const number = WidgetTree->ConstructWidget<USpinBox>(USpinBox::StaticClass(), FName(*FString::Printf(TEXT("ColorNumber%d"), index)));
		number->SetMinValue(0);
		number->SetMaxValue(index == 3 ? 5 : 255);
		number->SetDelta(index == 3 ? .01F : 1);
		number->SetMinDesiredWidth(84);
		number->SetMinFractionalDigits(index == 3 ? 2 : 0);
		number->SetMaxFractionalDigits(index == 3 ? 2 : 0);
		number->SetFont(PickerFont(16));
		number->SetForegroundColor(FLinearColor(.95F, .88F, .68F));
		auto numberStyle = number->GetWidgetStyle();
		FSlateBrush brush;
		brush.DrawAs = ESlateBrushDrawType::Box;
		brush.TintColor = FLinearColor(.025F, .05F, .08F);
		numberStyle.SetBackgroundBrush(brush).SetActiveBackgroundBrush(brush).SetHoveredBackgroundBrush(brush);
		numberStyle.SetActiveFillBrush(brush).SetInactiveFillBrush(brush).SetHoveredFillBrush(brush);
		number->SetWidgetStyle(numberStyle);
		_numbers.Add(number);
		if (index < 3)
		{
			rgb->AddChildToHorizontalBox(PickerText(*WidgetTree, TArray<FString>{TEXT("R"), TEXT("G"), TEXT("B")}[index]))->SetPadding(FMargin(0, 5, 6, 0));
			rgb->AddChildToHorizontalBox(number)->SetPadding(FMargin(0, 0, 12, 0));
		}
	}
	_numbers[0]->OnValueChanged.AddDynamic(this, &UTODColorPickerWidget::RedChanged);
	_numbers[1]->OnValueChanged.AddDynamic(this, &UTODColorPickerWidget::GreenChanged);
	_numbers[2]->OnValueChanged.AddDynamic(this, &UTODColorPickerWidget::BlueChanged);
	_numbers[3]->OnValueChanged.AddDynamic(this, &UTODColorPickerWidget::GainChanged);
	addExplanation(TEXT("R 빨강 · G 초록 · B 파랑의 양을 0~255로 조절합니다."));
	TObjectPtr<UHorizontalBox> const hexRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	body->AddChildToVerticalBox(hexRow)->SetPadding(FMargin(0, 0, 0, 14));
	hexRow->AddChildToHorizontalBox(PickerText(*WidgetTree, TEXT("HEX")))->SetPadding(FMargin(0, 6, 20, 0));
	_hex = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("ColorHex"));
	auto hexStyle = _hex->GetWidgetStyle();
	hexStyle.SetFont(PickerFont(16));
	hexStyle.SetForegroundColor(FLinearColor(.95F, .88F, .68F));
	hexStyle.BackgroundImageNormal.TintColor = FLinearColor(.025F, .05F, .08F);
	hexStyle.BackgroundImageHovered.TintColor = FLinearColor(.04F, .07F, .1F);
	hexStyle.BackgroundImageFocused.TintColor = FLinearColor(.04F, .07F, .1F);
	_hex->SetWidgetStyle(hexStyle);
	_hex->SetMinDesiredWidth(200);
	_hex->OnTextChanged.AddDynamic(this, &UTODColorPickerWidget::HexChanged);
	hexRow->AddChildToHorizontalBox(_hex);
	addExplanation(TEXT("HEX는 같은 색을 #RRGGBB 형식으로 입력합니다."));
	TObjectPtr<UHorizontalBox> const gain = WidgetTree->ConstructWidget<UHorizontalBox>();
	body->AddChildToVerticalBox(gain)->SetPadding(FMargin(0, 0, 0, 8));
	gain->AddChildToHorizontalBox(PickerText(*WidgetTree, TEXT("밝기 배율")))->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	_gainSlider = WidgetTree->ConstructWidget<USlider>();
	_gainSlider->SetMinValue(0);
	_gainSlider->SetMaxValue(5);
	_gainSlider->SetStepSize(.01F);
	_gainSlider->SetSliderHandleColor(FLinearColor(.95F, .75F, .25F));
	_gainSlider->OnValueChanged.AddDynamic(this, &UTODColorPickerWidget::GainChanged);
	TObjectPtr<UHorizontalBoxSlot> const gainSlot = gain->AddChildToHorizontalBox(_gainSlider);
	gainSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	gainSlot->SetVerticalAlignment(VAlign_Center);
	gainSlot->SetPadding(FMargin(8, 0, 14, 0));
	gain->AddChildToHorizontalBox(_numbers[3]);
	body->AddChildToVerticalBox(PickerText(*WidgetTree, TEXT("밝기는 색과 별도로 조절합니다."), 12));
	_error = PickerText(*WidgetTree, TEXT(""), 12);
	_error->SetColorAndOpacity(FLinearColor(1, .4F, .25F));
	body->AddChildToVerticalBox(_error)->SetPadding(FMargin(0, 10));
	TObjectPtr<UHorizontalBox> const actions = WidgetTree->ConstructWidget<UHorizontalBox>();
	body->AddChildToVerticalBox(actions);
	for (int32 index = 0; index < 2; ++index)
	{
		TObjectPtr<UButton> const button = WidgetTree->ConstructWidget<UButton>();
		button->SetBackgroundColor(index == 0 ? FLinearColor(.05F, .1F, .16F) : FLinearColor(.65F, .46F, .12F));
		TObjectPtr<UTextBlock> const text = PickerText(*WidgetTree, index == 0 ? TEXT("취소") : TEXT("적용"));
		text->SetJustification(ETextJustify::Center);
		button->SetContent(text);
		auto style = button->GetStyle();
		style.NormalPadding = FMargin(12, 10);
		style.PressedPadding = style.NormalPadding;
		button->SetStyle(style);
		TObjectPtr<UHorizontalBoxSlot> const slot = actions->AddChildToHorizontalBox(button);
		slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		slot->SetPadding(FMargin(index == 0 ? 0 : 8, 0, index == 0 ? 8 : 0, 0));
		if (index == 0)
		{
			button->OnClicked.AddDynamic(this, &UTODColorPickerWidget::Cancel);
		}
		else
		{
			_apply = button;
			button->OnClicked.AddDynamic(this, &UTODColorPickerWidget::Accept);
		}
	}
}

void UTODColorPickerWidget::InitializeColor(UTimeOfDaySettingsWidget& owner, FString const& title, FLinearColor const& color, float const gain, FString const& description)
{
	_owner = &owner;
	_title->SetText(FText::FromString(title));
	_targetDescription->SetText(FText::FromString(description));
	_color = color;
	_gain = gain;
	_before->SetBrushColor(color);
	Refresh();
}

void UTODColorPickerWidget::Refresh(bool const updateHex)
{
	_syncing = true;
	auto const rgb = _color.ToFColorSRGB();
	_numbers[0]->SetValue(rgb.R);
	_numbers[1]->SetValue(rgb.G);
	_numbers[2]->SetValue(rgb.B);
	_numbers[3]->SetValue(_gain);
	_gainSlider->SetValue(_gain);
	if (updateHex)
	{
		_hex->SetText(FText::FromString(FString::Printf(TEXT("#%02X%02X%02X"), rgb.R, rgb.G, rgb.B)));
	}
	auto const hsv = FLinearColor(rgb.R / 255.0F, rgb.G / 255.0F, rgb.B / 255.0F).LinearRGBToHSV();
	if (hsv.G > 0 && hsv.B > 0)
	{
		_selectedHue = hsv.R;
	}
	_square->SetHSV(_selectedHue, hsv.G, hsv.B);
	_hue->SetHSV(_selectedHue, hsv.G, hsv.B);
	_after->SetBrushColor(_color);
	_error->SetText(FText::GetEmpty());
	_valid = true;
	_apply->SetIsEnabled(true);
	_syncing = false;
}

void UTODColorPickerWidget::Preview()
{
	if (IsValid(_owner))
	{
		_owner->PreviewColor(_color, _gain);
	}
}

void UTODColorPickerWidget::SelectHSV(float const hue, float const saturation, float const value)
{
	_selectedHue = hue;
	auto const rgb = FLinearColor(hue, saturation, value).HSVToLinearRGB().ToFColor(false);
	_color = FLinearColor::FromSRGBColor(rgb);
	Refresh();
	Preview();
}

bool UTODColorPickerWidget::SetHex(FString const& text)
{
	auto clean = text.TrimStartAndEnd();
	clean.RemoveFromStart(TEXT("#"));
	_valid = clean.Len() == 6;
	for (auto const character : clean)
	{
		_valid &= FChar::IsHexDigit(character);
	}
	_apply->SetIsEnabled(_valid);
	if (!_valid)
	{
		_error->SetText(FText::FromString(TEXT("HEX는 #RRGGBB 형식의 6자리 색상입니다.")));
		return false;
	}
	_color = FLinearColor::FromSRGBColor(FColor::FromHex(clean));
	Refresh(false);
	Preview();
	return true;
}

void UTODColorPickerWidget::HexChanged(FText const& text)
{
	if (!_syncing)
	{
		auto const rgb = _color.ToFColorSRGB();
		auto const current = FString::Printf(TEXT("#%02X%02X%02X"), rgb.R, rgb.G, rgb.B);
		if (!text.ToString().Equals(current, ESearchCase::IgnoreCase))
		{
			SetHex(text.ToString());
		}
	}
}

void UTODColorPickerWidget::RedChanged(float const value)
{
	if (!_syncing)
	{
		auto rgb = _color.ToFColorSRGB();
		if (FMath::RoundToInt(value) == rgb.R)
		{
			return;
		}
		rgb.R = FMath::Clamp(FMath::RoundToInt(value), 0, 255);
		_color = FLinearColor::FromSRGBColor(rgb);
		Refresh();
		Preview();
	}
}

void UTODColorPickerWidget::GreenChanged(float const value)
{
	if (!_syncing)
	{
		auto rgb = _color.ToFColorSRGB();
		if (FMath::RoundToInt(value) == rgb.G)
		{
			return;
		}
		rgb.G = FMath::Clamp(FMath::RoundToInt(value), 0, 255);
		_color = FLinearColor::FromSRGBColor(rgb);
		Refresh();
		Preview();
	}
}

void UTODColorPickerWidget::BlueChanged(float const value)
{
	if (!_syncing)
	{
		auto rgb = _color.ToFColorSRGB();
		if (FMath::RoundToInt(value) == rgb.B)
		{
			return;
		}
		rgb.B = FMath::Clamp(FMath::RoundToInt(value), 0, 255);
		_color = FLinearColor::FromSRGBColor(rgb);
		Refresh();
		Preview();
	}
}

void UTODColorPickerWidget::GainChanged(float const value)
{
	if (!_syncing && !FMath::IsNearlyEqual(value, _gain))
	{
		_gain = FMath::Clamp(value, 0.0F, 5.0F);
		Refresh();
		Preview();
	}
}

void UTODColorPickerWidget::Accept() { Finish(true); }
void UTODColorPickerWidget::Cancel() { Finish(false); }

void UTODColorPickerWidget::Finish(bool const accept)
{
	if (_finished || (accept && !_valid))
	{
		return;
	}
	_finished = true;
	if (IsValid(_owner))
	{
		_owner->FinishColor(accept);
	}
	RemoveFromParent();
}

FReply UTODColorPickerWidget::NativeOnPreviewKeyDown(FGeometry const& geometry, FKeyEvent const& event)
{
	if (event.GetKey() == EKeys::Escape)
	{
		Finish(false);
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(geometry, event);
}

void UTODColorPickerWidget::NativeTick(FGeometry const& geometry, float const deltaSeconds)
{
	Super::NativeTick(geometry, deltaSeconds);
	if (!IsValid(_owner) || _owner->GetVisibility() == ESlateVisibility::Collapsed)
	{
		Finish(false);
		return;
	}
	auto const viewportScale = FMath::Max(.01F, UWidgetLayoutLibrary::GetViewportScale(this));
	auto const viewport = UWidgetLayoutLibrary::GetViewportSize(this) / viewportScale;
	auto const panel = _owner->GetCachedGeometry().GetAbsoluteSize().X / viewportScale;
	// 가로 화면은 패널 옆, 세로 화면은 화면 안쪽 중앙에 배치한다.
	auto const scale = FMath::Min3(1.0, (viewport.X - 32) / 500, (viewport.Y - 32) / 700);
	auto const size = FVector2D(500, 700) * FMath::Max(.1, scale);
	auto const left = viewport.X > viewport.Y && panel + 16 + size.X <= viewport.X - 16 ? panel + 16 : (viewport.X - size.X) / 2;
	_slot->SetPosition(FVector2D(left, (viewport.Y - size.Y) / 2));
	_slot->SetSize(size);
}

FBox2D UTODColorPickerWidget::GetPopupBounds() const
{
	return FBox2D(_slot->GetPosition(), _slot->GetPosition() + _slot->GetSize());
}

FReply UTODColorPickerWidget::NativeOnKeyDown(FGeometry const& geometry, FKeyEvent const& event)
{
	// 입력칸이나 버튼이 처리하지 않은 키도 게임으로 넘기지 않는다.
	return FReply::Handled();
}

FReply UTODColorPickerWidget::NativeOnMouseButtonDown(FGeometry const& geometry, FPointerEvent const& event)
{
	return FReply::Handled();
}

FReply UTODColorPickerWidget::NativeOnMouseWheel(FGeometry const& geometry, FPointerEvent const& event)
{
	return FReply::Handled();
}
