#include "GraphicsSettingsWidget.h"
#include "GraphicsSettingsComponent.h"
#include "GraphicsSetting.h"
#include "TestLevelHUDWidget.h"
#include "CameraSettingsPreset.h"
#include "CameraSettingsWidget.h"
#include "WorldTimeSubsystem.h"
#include "GameplayInputPolicy.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/WidgetSwitcher.h"
#include "Components/SpinBox.h"
#include "Components/Slider.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/CheckBox.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/EditableTextBox.h"
#include "Engine/Font.h"

namespace
{
	FSlateFontInfo GraphicsFont(int32 const size)
	{
		TObjectPtr<UFont> const font = LoadObject<UFont>(nullptr, TEXT("/Game/UI/Fonts/F_NanumGothic.F_NanumGothic"));
		return FSlateFontInfo(font, size);
	}
	TObjectPtr<UTextBlock> GraphicsText(UWidgetTree& tree, FString const& text, int32 const size = 15)
	{
		TObjectPtr<UTextBlock> const label = tree.ConstructWidget<UTextBlock>();
		label->SetFont(GraphicsFont(size));
		label->SetColorAndOpacity(FLinearColor(0.93F, 0.90F, 0.82F));
		label->SetText(FText::FromString(text));
		label->SetAutoWrapText(true);
		return label;
	}
}

void UGraphicsControlBinding::Click()
{
	_owner->Execute(_id);
}

void UGraphicsControlBinding::Changed(float const value)
{
	_owner->Edit(_id, value);
}

void UGraphicsControlBinding::Toggled(bool const checked)
{
	_owner->Edit(_id, checked ? 1 : 0);
}

void UGraphicsControlBinding::Selected(FString const selected, ESelectInfo::Type const type)
{
	_owner->Edit(_id, _choice->FindOptionIndex(selected));
}

void UGraphicsSettingsWidget::AddButton(UVerticalBox& parent, FName const id, FString const& text)
{
	TObjectPtr<UButton> const button = WidgetTree->ConstructWidget<UTestLevelHUDButton>(UTestLevelHUDButton::StaticClass(), id);
	button->SetBackgroundColor(FLinearColor(.05F, .10F, .16F));
	auto style = button->GetStyle();
	style.NormalPadding = FMargin(8, 8);
	style.PressedPadding = FMargin(8, 8);
	button->SetStyle(style);
	button->SetContent(GraphicsText(*WidgetTree, text, 14));
	parent.AddChildToVerticalBox(button)->SetPadding(FMargin(2, 3));
	TObjectPtr<UGraphicsControlBinding> const binding = NewObject<UGraphicsControlBinding>(this);
	binding->_owner = this;
	binding->_id = id;
	button->OnClicked.AddDynamic(binding, &UGraphicsControlBinding::Click);
	_bindings.Add(binding);
}

void UGraphicsSettingsWidget::AddSetting(UVerticalBox& parent, FName const id)
{
	for (auto const& setting : GetGraphicsSettings())
	{
		if (setting._id != id)
		{
			continue;
		}
		auto const name = id.ToString();
		auto const prefix = name.LeftChop(1);
		auto const grouped = name.EndsWith(TEXT("R"), ESearchCase::CaseSensitive) || name.EndsWith(TEXT("G"), ESearchCase::CaseSensitive) || name.EndsWith(TEXT("B"), ESearchCase::CaseSensitive);
		auto const hasGroup = grouped && GetGraphicsSettings().ContainsByPredicate([&](auto const& item) { return item._id == FName(*(prefix + TEXT("R"))); }) && GetGraphicsSettings().ContainsByPredicate([&](auto const& item) { return item._id == FName(*(prefix + TEXT("G"))); }) && GetGraphicsSettings().ContainsByPredicate([&](auto const& item) { return item._id == FName(*(prefix + TEXT("B"))); });
		if (hasGroup && !name.EndsWith(TEXT("R")))
		{
			return;
		}
		TObjectPtr<UGraphicsControlBinding> const binding = NewObject<UGraphicsControlBinding>(this);
		binding->_owner = this;
		binding->_id = id;
		_bindings.Add(binding);
		auto const addDescription = [&]()
		{
			TObjectPtr<UTextBlock> const description = GraphicsText(*WidgetTree, setting._description, 12);
			description->Rename(*(id.ToString() + TEXT("Description")));
			description->SetColorAndOpacity(FLinearColor(.72F, .77F, .82F));
			description->SetAutoWrapText(false);
			description->SetVisibility(ESlateVisibility::HitTestInvisible);
			TObjectPtr<UScaleBox> const fit = WidgetTree->ConstructWidget<UScaleBox>();
			fit->SetStretch(EStretch::ScaleToFit);
			fit->SetStretchDirection(EStretchDirection::DownOnly);
			TObjectPtr<UScaleBoxSlot> const slot = CastChecked<UScaleBoxSlot>(fit->AddChild(description));
			slot->SetHorizontalAlignment(HAlign_Left);
			slot->SetVerticalAlignment(VAlign_Center);
			parent.AddChildToVerticalBox(fit)->SetPadding(FMargin(0, 0, 0, 8));
		};
		if (hasGroup)
		{
			parent.AddChildToVerticalBox(GraphicsText(*WidgetTree, setting._label.LeftChop(2)))->SetPadding(FMargin(0, 12, 0, 4));
			addDescription();
			TObjectPtr<UHorizontalBox> const row = WidgetTree->ConstructWidget<UHorizontalBox>();
			parent.AddChildToVerticalBox(row)->SetPadding(FMargin(0, 0, 0, 5));
			for (int32 channel = 0; channel < 3; ++channel)
			{
				auto const suffix = FString::Chr(TEXT("RGB")[channel]);
				TObjectPtr<UGraphicsControlBinding> part = binding;
				if (channel != 0)
				{
					part = NewObject<UGraphicsControlBinding>(this);
					part->_owner = this;
					part->_id = FName(*(prefix + suffix));
					_bindings.Add(part);
				}
				TObjectPtr<UVerticalBox> const column = WidgetTree->ConstructWidget<UVerticalBox>();
				row->AddChildToHorizontalBox(column)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				column->AddChildToVerticalBox(GraphicsText(*WidgetTree, prefix == TEXT("PcDirection") ? FString::Chr(TEXT("XYZ")[channel]) : suffix, 12));
				part->_number = WidgetTree->ConstructWidget<USpinBox>(USpinBox::StaticClass(), FName(*(part->_id.ToString() + TEXT("Number"))));
				part->_number->SetMinValue(setting._minimum);
				part->_number->SetMaxValue(setting._maximum);
				part->_number->SetDelta(setting._step);
				part->_number->SetMinDesiredWidth(90);
				part->_number->SetFont(GraphicsFont(14));
				part->_number->SetMaxFractionalDigits(3);
				part->_number->SetForegroundColor(FLinearColor(.95F, .88F, .68F));
				auto style = part->_number->GetWidgetStyle();
				FSlateBrush brush;
				brush.DrawAs = ESlateBrushDrawType::Box;
				brush.TintColor = FLinearColor(.015F, .035F, .065F);
				style.SetBackgroundBrush(brush).SetActiveBackgroundBrush(brush).SetHoveredBackgroundBrush(brush).SetActiveFillBrush(brush).SetInactiveFillBrush(brush).SetHoveredFillBrush(brush);
				part->_number->SetWidgetStyle(style);
				column->AddChildToVerticalBox(part->_number)->SetPadding(FMargin(0, 0, 6, 0));
				part->_number->OnValueChanged.AddDynamic(part, &UGraphicsControlBinding::Changed);
			}
			return;
		}
		auto const choices = GetGraphicsChoices(id);
		if (!choices.IsEmpty())
		{
			parent.AddChildToVerticalBox(GraphicsText(*WidgetTree, setting._label))->SetPadding(FMargin(0, 12, 0, 4));
			addDescription();
			binding->_choice = WidgetTree->ConstructWidget<UCameraChoiceBox>(UCameraChoiceBox::StaticClass(), FName(*(id.ToString() + TEXT("Choice"))));
			for (auto const& choice : choices)
			{
				binding->_choice->AddOption(choice);
			}
			binding->_choice->OnSelectionChanged.AddDynamic(binding, &UGraphicsControlBinding::Selected);
			parent.AddChildToVerticalBox(binding->_choice)->SetPadding(FMargin(0, 0, 0, 5));
			return;
		}
		if (id == TEXT("Watercolor") || id == TEXT("Foliage") || id == TEXT("ColorCorrection") || id == TEXT("BackgroundEnabled"))
		{
			binding->_toggle = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass(), FName(*(id.ToString() + TEXT("Toggle"))));
			TObjectPtr<UTextBlock> const toggleLabel = GraphicsText(*WidgetTree, setting._label);
			toggleLabel->SetAutoWrapText(false);
			binding->_toggle->SetContent(toggleLabel);
			binding->_toggle->OnCheckStateChanged.AddDynamic(binding, &UGraphicsControlBinding::Toggled);
			parent.AddChildToVerticalBox(binding->_toggle)->SetPadding(FMargin(0, 12, 0, 4));
			addDescription();
			return;
		}
		parent.AddChildToVerticalBox(GraphicsText(*WidgetTree, setting._label))->SetPadding(FMargin(0, 12, 0, 4));
		addDescription();
		TObjectPtr<UHorizontalBox> const row = WidgetTree->ConstructWidget<UHorizontalBox>();
		parent.AddChildToVerticalBox(row)->SetPadding(FMargin(0, 0, 0, 5));
		binding->_slider = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass(), FName(*(id.ToString() + TEXT("Slider"))));
		binding->_slider->SetMinValue(setting._minimum);
		binding->_slider->SetMaxValue(setting._maximum);
		binding->_slider->SetStepSize(setting._step);
		binding->_slider->SetSliderHandleColor(FLinearColor(.95F, .75F, .25F));
		TObjectPtr<UHorizontalBoxSlot> const sliderSlot = row->AddChildToHorizontalBox(binding->_slider);
		sliderSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		sliderSlot->SetVerticalAlignment(VAlign_Center);
		sliderSlot->SetPadding(FMargin(0, 0, 12, 0));
		binding->_number = WidgetTree->ConstructWidget<USpinBox>(USpinBox::StaticClass(), FName(*(id.ToString() + TEXT("Number"))));
		binding->_number->SetMinValue(setting._minimum);
		binding->_number->SetMaxValue(setting._maximum);
		binding->_number->SetMinSliderValue(setting._minimum);
		binding->_number->SetMaxSliderValue(setting._maximum);
		binding->_number->SetDelta(setting._step);
		binding->_number->SetMinDesiredWidth(95);
		binding->_number->SetFont(GraphicsFont(15));
		binding->_number->SetMaxFractionalDigits(setting._step < 1 ? 3 : 0);
		binding->_number->SetForegroundColor(FLinearColor(.95F, .88F, .68F));
		auto style = binding->_number->GetWidgetStyle();
		FSlateBrush brush;
		brush.DrawAs = ESlateBrushDrawType::Box;
		brush.TintColor = FLinearColor(.015F, .035F, .065F);
		style.SetBackgroundBrush(brush).SetActiveBackgroundBrush(brush).SetHoveredBackgroundBrush(brush).SetActiveFillBrush(brush).SetInactiveFillBrush(brush).SetHoveredFillBrush(brush);
		binding->_number->SetWidgetStyle(style);
		row->AddChildToHorizontalBox(binding->_number);
		binding->_slider->OnValueChanged.AddDynamic(binding, &UGraphicsControlBinding::Changed);
		binding->_number->OnValueChanged.AddDynamic(binding, &UGraphicsControlBinding::Changed);
		return;
	}
}

void UGraphicsSettingsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(false);
	TObjectPtr<UBorder> const outline = WidgetTree->ConstructWidget<UBorder>();
	_panel = outline;
	outline->SetBrushColor(FLinearColor(.75F, .59F, .22F));
	outline->SetPadding(FMargin(1));
	TObjectPtr<UOverlay> const overlay = WidgetTree->ConstructWidget<UOverlay>();
	WidgetTree->RootWidget = overlay;
	overlay->AddChildToOverlay(outline)->SetHorizontalAlignment(HAlign_Fill);
	TObjectPtr<UBorder> const background = WidgetTree->ConstructWidget<UBorder>();
	background->SetBrushColor(FLinearColor(.012F, .022F, .04F, .98F));
	background->SetPadding(FMargin(16));
	outline->SetContent(background);
	TObjectPtr<UVerticalBox> const body = WidgetTree->ConstructWidget<UVerticalBox>();
	background->SetContent(body);
	TObjectPtr<UHorizontalBox> const heading = WidgetTree->ConstructWidget<UHorizontalBox>();
	body->AddChildToVerticalBox(heading);
	heading->AddChildToHorizontalBox(GraphicsText(*WidgetTree, TEXT("그래픽 설정"), 23))->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TObjectPtr<UVerticalBox> const close = WidgetTree->ConstructWidget<UVerticalBox>();
	heading->AddChildToHorizontalBox(close);
	AddButton(*close, TEXT("Close"), TEXT("닫기"));
	TObjectPtr<UHorizontalBox> const compare = WidgetTree->ConstructWidget<UHorizontalBox>();
	body->AddChildToVerticalBox(compare)->SetPadding(FMargin(0, 8));
	for (auto const& pair : TArray<TPair<FName, FString>>{{TEXT("Default"), TEXT("A 패키지 기본")}, {TEXT("Candidate"), TEXT("B 조정값")}})
	{
		TObjectPtr<UVerticalBox> const column = WidgetTree->ConstructWidget<UVerticalBox>();
		compare->AddChildToHorizontalBox(column)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		AddButton(*column, pair.Key, pair.Value);
	}
	body->AddChildToVerticalBox(GraphicsText(*WidgetTree, TEXT("아트 프리셋 · 선택 후 모든 표현 옵션 조정 가능"), 13))->SetPadding(FMargin(0, 2, 0, 6));
	_style = WidgetTree->ConstructWidget<UCameraChoiceBox>(UCameraChoiceBox::StaticClass(), TEXT("GraphicsStyleChoice"));
	for (int32 style = 0; style < 4; ++style)
	{
		_style->AddOption(GetGraphicsStyleName(style));
	}
	body->AddChildToVerticalBox(_style);
	_style->OnSelectionChanged.AddDynamic(this, &UGraphicsSettingsWidget::StyleChanged);
	TObjectPtr<UHorizontalBox> const presetActions = WidgetTree->ConstructWidget<UHorizontalBox>();
	body->AddChildToVerticalBox(presetActions);
	for (auto const& pair : TArray<TPair<FName, FString>>{{TEXT("SavePreset"), TEXT("새로 저장")}, {TEXT("OverwritePreset"), TEXT("덮어쓰기")}, {TEXT("RenamePreset"), TEXT("이름 변경")}, {TEXT("DeletePreset"), TEXT("삭제")}})
	{
		TObjectPtr<UVerticalBox> const column = WidgetTree->ConstructWidget<UVerticalBox>();
		presetActions->AddChildToHorizontalBox(column)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		AddButton(*column, pair.Key, pair.Value);
	}
	TObjectPtr<UHorizontalBox> const tabs = WidgetTree->ConstructWidget<UHorizontalBox>();
	body->AddChildToVerticalBox(tabs)->SetPadding(FMargin(0, 10));
	for (auto const& pair : TArray<TPair<FName, FString>>{{TEXT("ColorTab"), TEXT("색감")}, {TEXT("ToonTab"), TEXT("명암·카툰")}, {TEXT("EffectTab"), TEXT("질감·효과")}})
	{
		TObjectPtr<UVerticalBox> const column = WidgetTree->ConstructWidget<UVerticalBox>();
		tabs->AddChildToHorizontalBox(column)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		AddButton(*column, pair.Key, pair.Value);
	}
	_pages = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(), TEXT("GraphicsPages"));
	body->AddChildToVerticalBox(_pages)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	for (int32 page = 0; page < 3; ++page)
	{
		TObjectPtr<UScrollBox> const scroll = WidgetTree->ConstructWidget<UScrollBox>();
		_pages->AddChild(scroll);
		TObjectPtr<UVerticalBox> const content = WidgetTree->ConstructWidget<UVerticalBox>();
		scroll->AddChild(content);
		if (page == 1)
		{
			content->AddChildToVerticalBox(GraphicsText(*WidgetTree, TEXT("PC는 플레이어 캐릭터입니다. 음영 방식을 먼저 선택하세요."), 12));
		}
		for (bool const choicesFirst : {true, false})
		{
			for (auto const& setting : GetGraphicsSettings())
			{
				auto const selector = !GetGraphicsChoices(setting._id).IsEmpty() || setting._id == TEXT("ColorCorrection") || setting._id == TEXT("BackgroundEnabled");
				if (setting._page == page && selector == choicesFirst)
				{
					AddSetting(*content, setting._id);
				}
			}
		}
	}
	_lock = WidgetTree->ConstructWidget<UCheckBox>();
	_lock->SetContent(GraphicsText(*WidgetTree, TEXT("비교 중 시각 고정"), 13));
	_lock->SetIsChecked(true);
	_lock->OnCheckStateChanged.AddDynamic(this, &UGraphicsSettingsWidget::LockChanged);
	body->AddChildToVerticalBox(_lock)->SetPadding(FMargin(0, 10, 0, 4));
	body->AddChildToVerticalBox(GraphicsText(*WidgetTree, TEXT("시간·광원·안개는 환경 · TOD에서 조정"), 12));
	_selection = GraphicsText(*WidgetTree, TEXT(""), 13);
	body->AddChildToVerticalBox(_selection)->SetPadding(FMargin(0, 10, 0, 3));
	TObjectPtr<UHorizontalBox> const files = WidgetTree->ConstructWidget<UHorizontalBox>();
	body->AddChildToVerticalBox(files);
	for (auto const& pair : TArray<TPair<FName, FString>>{{TEXT("Export"), TEXT("내보내기")}, {TEXT("Import"), TEXT("B로 불러오기")}})
	{
		TObjectPtr<UVerticalBox> const column = WidgetTree->ConstructWidget<UVerticalBox>();
		files->AddChildToHorizontalBox(column)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		AddButton(*column, pair.Key, pair.Value);
	}
	TObjectPtr<UHorizontalBox> const resetRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	body->AddChildToVerticalBox(resetRow);
	for (auto const& pair : TArray<TPair<FName, FString>>{{TEXT("Reset"), TEXT("B 전체 기본값 복원")}, {TEXT("Undo"), TEXT("되돌리기")}})
	{
		TObjectPtr<UVerticalBox> const column = WidgetTree->ConstructWidget<UVerticalBox>();
		resetRow->AddChildToHorizontalBox(column)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		AddButton(*column, pair.Key, pair.Value);
	}
	WidgetTree->FindWidget(TEXT("Reset"))->SetToolTipText(FText::FromString(TEXT("기본 제공 네 프리셋의 B 값을 초기화합니다. 저장한 사용자 프리셋과 패키지 기본값은 유지합니다.")));
	WidgetTree->FindWidget(TEXT("Undo"))->SetToolTipText(FText::FromString(TEXT("초기화 또는 불러오기 이전의 설정을 한 단계 복구합니다.")));
	_status = GraphicsText(*WidgetTree, TEXT("패키지 기본값 고정 · B는 종료 시 자동 보관"), 12);
	body->AddChildToVerticalBox(_status);
	_popup = WidgetTree->ConstructWidget<UBorder>();
	_popup->SetBrushColor(FLinearColor(.015F, .025F, .045F, 1));
	_popup->SetPadding(FMargin(16));
	TObjectPtr<UOverlaySlot> const popupSlot = overlay->AddChildToOverlay(_popup);
	popupSlot->SetHorizontalAlignment(HAlign_Fill);
	popupSlot->SetVerticalAlignment(VAlign_Center);
	TObjectPtr<UVerticalBox> const popupBody = WidgetTree->ConstructWidget<UVerticalBox>();
	_popup->SetContent(popupBody);
	_popupTitle = GraphicsText(*WidgetTree, TEXT(""), 18);
	popupBody->AddChildToVerticalBox(_popupTitle)->SetPadding(FMargin(0, 0, 0, 10));
	_presetName = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("GraphicsPresetName"));
	auto nameStyle = _presetName->GetWidgetStyle();
	nameStyle.SetFont(GraphicsFont(15));
	nameStyle.SetForegroundColor(FLinearColor(.93F, .90F, .82F));
	FSlateBrush nameBackground;
	nameBackground.DrawAs = ESlateBrushDrawType::Box;
	nameBackground.TintColor = FLinearColor(.04F, .07F, .11F);
	nameStyle.BackgroundImageNormal = nameBackground;
	nameStyle.BackgroundImageHovered = nameBackground;
	nameStyle.BackgroundImageFocused = nameBackground;
	nameStyle.BackgroundImageReadOnly = nameBackground;
	_presetName->SetWidgetStyle(nameStyle);
	_presetName->SetHintText(FText::FromString(TEXT("프리셋 이름 (최대 40자)")));
	popupBody->AddChildToVerticalBox(_presetName);
	_popupError = GraphicsText(*WidgetTree, TEXT(""), 12);
	popupBody->AddChildToVerticalBox(_popupError)->SetPadding(FMargin(0, 8));
	AddButton(*popupBody, TEXT("PopupAccept"), TEXT("확인"));
	AddButton(*popupBody, TEXT("PopupCancel"), TEXT("취소"));
	_popup->SetVisibility(ESlateVisibility::Collapsed);
}

void UGraphicsSettingsWidget::OpenPresetPopup(FName const action)
{
	_popupAction = action;
	auto const names = _component->GetPresetNames();
	auto const selected = _component->GetSelectedPreset();
	_popupTitle->SetText(FText::FromString(action == TEXT("SavePreset") ? TEXT("새 사용자 프리셋 저장") : action == TEXT("RenamePreset") ? TEXT("프리셋 이름 변경") : action == TEXT("DeletePreset") ? TEXT("선택한 사용자 프리셋 삭제") : TEXT("현재 조정값으로 덮어쓰기")));
	_presetName->SetText(FText::FromString(action == TEXT("SavePreset") ? TEXT("") : names[selected]));
	_presetName->SetIsReadOnly(action == TEXT("DeletePreset") || action == TEXT("OverwritePreset"));
	_popupError->SetText(FText::FromString(action == TEXT("DeletePreset") ? TEXT("삭제 후에도 현재 화면은 유지됩니다. 되돌리기로 복구할 수 있습니다.") : TEXT("기본 제공 프리셋은 변경되지 않습니다.")));
	_popup->SetVisibility(ESlateVisibility::Visible);
	_panel->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (action == TEXT("SavePreset") || action == TEXT("RenamePreset"))
	{
		_presetName->SetKeyboardFocus();
	}
}

void UGraphicsSettingsWidget::SetComponent(UGraphicsSettingsComponent& component)
{
	_component = &component;
	Refresh();
}

void UGraphicsSettingsWidget::BeginReview()
{
	if (_reviewing)
	{
		return;
	}
	_clock = GetGameInstance()->GetSubsystem<UWorldTimeSubsystem>();
	_reviewing = true;
	_previousPaused = IsValid(_clock) && _clock->IsPaused();
	LockChanged(_lock->IsChecked());
	Refresh();
}

void UGraphicsSettingsWidget::EndReview()
{
	if (IsValid(_popup) && _popup->GetVisibility() != ESlateVisibility::Collapsed)
	{
		_popup->SetVisibility(ESlateVisibility::Collapsed);
		_panel->SetVisibility(ESlateVisibility::Visible);
		FSlateApplication::Get().ClearKeyboardFocus(EFocusCause::Cleared);
	}
	if (_reviewing && IsValid(_clock) && _lock->IsChecked())
	{
		_clock->SetPaused(_previousPaused);
	}
	_reviewing = false;
}

void UGraphicsSettingsWidget::NativeDestruct()
{
	EndReview();
	Super::NativeDestruct();
}

void UGraphicsSettingsWidget::LockChanged(bool const checked)
{
	if (_reviewing && IsValid(_clock))
	{
		_clock->SetPaused(checked || _previousPaused);
	}
}

void UGraphicsSettingsWidget::Status(FString const& text)
{
	_status->SetText(FText::FromString(text));
}

void UGraphicsSettingsWidget::StyleChanged(FString const selected, ESelectInfo::Type const type)
{
	if (!_refreshing && IsValid(_component))
	{
		auto const index = _style->FindOptionIndex(selected);
		if (index < 4)
		{
			_component->SelectStyle(index);
		}
		else
		{
			_component->SelectUserPreset(index - 4);
		}
		Status(TEXT("선택한 프리셋의 B 조정값을 적용했습니다. 다른 프리셋의 편집값도 유지됩니다."));
		Refresh();
	}
}

void UGraphicsSettingsWidget::Edit(FName const id, float const value)
{
	if (!_refreshing && IsValid(_component))
	{
		_component->Edit(id, value);
		Refresh();
	}
}

void UGraphicsSettingsWidget::Execute(FName const action)
{
	if (action == TEXT("Close"))
	{
		_closeRequested.ExecuteIfBound();
		return;
	}
	if (!IsValid(_component))
	{
		return;
	}
	if (action == TEXT("SavePreset") || action == TEXT("RenamePreset") || action == TEXT("OverwritePreset") || action == TEXT("DeletePreset"))
	{
		OpenPresetPopup(action);
		return;
	}
	if (action == TEXT("PopupAccept"))
	{
		FString error;
		bool success = true;
		if (_popupAction == TEXT("DeletePreset"))
		{
			_component->DeleteUserPreset();
		}
		else
		{
			auto const name = _presetName->GetText().ToString();
			success = _popupAction == TEXT("RenamePreset") ? _component->RenameUserPreset(name, error) : _component->SaveUserPreset(name, _popupAction == TEXT("OverwritePreset"), error);
		}
		if (!success)
		{
			_popupError->SetText(FText::FromString(error));
			return;
		}
		Status(TEXT("사용자 프리셋 목록을 저장했습니다."));
	}
	if (action == TEXT("PopupAccept") || action == TEXT("PopupCancel"))
	{
		_popup->SetVisibility(ESlateVisibility::Collapsed);
		FSlateApplication::Get().ClearKeyboardFocus(EFocusCause::Cleared);
		_panel->SetVisibility(ESlateVisibility::Visible);
		Refresh();
		return;
	}
	if (action == TEXT("Default") || action == TEXT("Candidate"))
	{
		_component->SelectDefaults(action == TEXT("Default"));
	}
	else if (action == TEXT("ColorTab") || action == TEXT("ToonTab") || action == TEXT("EffectTab"))
	{
		_pages->SetActiveWidgetIndex(action == TEXT("ColorTab") ? 0 : action == TEXT("ToonTab") ? 1 : 2);
	}
	else if (action == TEXT("Reset"))
	{
		_component->ResetCandidate();
		Status(TEXT("기본 제공 프리셋의 B 값을 초기화했습니다. 사용자 프리셋은 유지합니다."));
	}
	else if (action == TEXT("Undo"))
	{
		_component->Undo();
		Status(TEXT("초기화·불러오기 이전의 조정값을 복구했습니다."));
	}
	else if (action == TEXT("Export") || action == TEXT("Import"))
	{
		FString path;
		FString error;
		if (FCameraSettingsPreset::ChooseFile(action == TEXT("Export"), path, error, TEXT("그래픽"), TEXT("GraphicsPresets")))
		{
			auto const success = action == TEXT("Export") ? _component->ExportPreset(path, error) : _component->ImportPreset(path, error);
			Status(success ? (action == TEXT("Export") ? TEXT("현재 A/B 설정과 포함된 프리셋 목록을 내보냈습니다.") : TEXT("설정과 사용자 프리셋 목록을 B로 불러왔습니다. 되돌릴 수 있습니다.")) : error);
		}
		else if (!error.IsEmpty())
		{
			Status(error);
		}
	}
	Refresh();
}

void UGraphicsSettingsWidget::Refresh()
{
	if (!IsValid(_component))
	{
		return;
	}
	TGuardValue<bool> const guard(_refreshing, true);
	auto const names = _component->GetPresetNames();
	bool changed = _style->GetOptionCount() != names.Num();
	for (int32 index = 0; !changed && index < names.Num(); ++index)
	{
		changed = _style->GetOptionAtIndex(index) != names[index];
	}
	if (changed)
	{
		_style->ClearOptions();
		for (auto const& name : names)
		{
			_style->AddOption(name);
		}
	}
	_style->SetSelectedIndex(_component->GetSelectedPreset());
	for (auto const id : {TEXT("OverwritePreset"), TEXT("RenamePreset"), TEXT("DeletePreset")})
	{
		WidgetTree->FindWidget(FName(id))->SetIsEnabled(_component->IsUserPreset());
	}
	_selection->SetText(FText::FromString(_component->IsViewingDefaults() ? TEXT("화면·내보낼 설정: A 패키지 기본") : TEXT("화면·내보낼 설정: B 조정값")));
	if (_component->IsModified())
	{
		_selection->SetText(FText::FromString(TEXT("B 조정값 · 선택한 프리셋에서 수정됨")));
	}
	for (auto const name : {TEXT("Default"), TEXT("Candidate"), TEXT("ColorTab"), TEXT("ToonTab"), TEXT("EffectTab")})
	{
		auto const selected = FString(name) == TEXT("Default") ? _component->IsViewingDefaults() : FString(name) == TEXT("Candidate") ? !_component->IsViewingDefaults() : FString(name) == TEXT("ColorTab") ? _pages->GetActiveWidgetIndex() == 0 : FString(name) == TEXT("ToonTab") ? _pages->GetActiveWidgetIndex() == 1 : _pages->GetActiveWidgetIndex() == 2;
		TObjectPtr<UButton> const button = CastChecked<UButton>(WidgetTree->FindWidget(FName(name)));
		button->SetBackgroundColor(selected ? FLinearColor(.8F, .55F, .12F) : FLinearColor(.05F, .1F, .16F));
	}
	for (auto const& binding : _bindings)
	{
		auto const supported = _component->IsSupported(binding->_id);
		auto const reason = FText::FromString(TEXT("현재 스타일 또는 레벨에서 지원하지 않는 항목입니다."));
		if (IsValid(binding->_slider))
		{
			binding->_slider->SetValue(_component->GetValue(binding->_id));
			binding->_number->SetValue(_component->GetValue(binding->_id));
			binding->_slider->SetIsEnabled(supported);
			binding->_number->SetIsEnabled(supported);
			binding->_slider->SetToolTipText(supported ? FText::GetEmpty() : reason);
			binding->_number->SetToolTipText(supported ? FText::GetEmpty() : reason);
		}
		if (IsValid(binding->_toggle))
		{
			binding->_toggle->SetIsChecked(_component->GetValue(binding->_id) > .5F);
			binding->_toggle->SetIsEnabled(supported);
			binding->_toggle->SetToolTipText(supported ? FText::GetEmpty() : reason);
		}
		if (IsValid(binding->_number) && !IsValid(binding->_slider))
		{
			binding->_number->SetValue(_component->GetValue(binding->_id));
			binding->_number->SetIsEnabled(supported);
			binding->_number->SetToolTipText(supported ? FText::GetEmpty() : reason);
		}
		if (IsValid(binding->_choice))
		{
			binding->_choice->SetSelectedIndex(static_cast<int32>(_component->GetValue(binding->_id)));
			binding->_choice->SetIsEnabled(supported);
			binding->_choice->SetToolTipText(supported ? FText::GetEmpty() : reason);
		}
	}
}

void UGraphicsSettingsWidget::NativeTick(FGeometry const& geometry, float const deltaSeconds)
{
	Super::NativeTick(geometry, deltaSeconds);
	_elapsed += deltaSeconds;
	if (_elapsed > .25F && !GameplayInput::IsEditingText())
	{
		_elapsed = 0;
		Refresh();
	}
}
