#include "TimeOfDaySettingsWidget.h"
#include "TimeOfDayController.h"
#include "TODColorPickerWidget.h"
#include "TimeOfDayProfile.h"
#include "WorldTimeSubsystem.h"
#include "CameraSettingsPreset.h"
#include "GameplayInputPolicy.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/ExpandableArea.h"
#include "Components/WidgetSwitcher.h"
#include "Components/SpinBox.h"
#include "Components/Slider.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Font.h"

namespace
{
	FSlateFontInfo TODFont(int32 const size)
	{
		TObjectPtr<UFont> const font = LoadObject<UFont>(nullptr, TEXT("/Game/UI/Fonts/F_NanumGothic.F_NanumGothic"));
		return FSlateFontInfo(font, size);
	}
	TObjectPtr<UTextBlock> Text(UWidgetTree& tree, FString const& text, int32 const size = 15)
	{
		TObjectPtr<UTextBlock> const label = tree.ConstructWidget<UTextBlock>();
		label->SetFont(TODFont(size));
		label->SetColorAndOpacity(FLinearColor(0.92F, 0.89F, 0.8F));
		label->SetText(FText::FromString(text));
		label->SetAutoWrapText(true);
		return label;
	}
}

void UTODControlBinding::Click()
{
	_owner->Execute(_id);
}

void UTODControlBinding::NumberChanged(float const value)
{
	// 입력칸이 표시값을 다시 알릴 때 사용자 편집으로 처리하지 않는다.
	if (!FMath::IsNearlyEqual(value, _displayedValue))
	{
		_owner->Edit(_id, value);
	}
}

void UTODControlBinding::ToggleChanged(bool const checked)
{
	NumberChanged(checked ? 1 : 0);
}

void UTODControlBinding::SliderChanged(float const value)
{
	if (!FMath::IsNearlyEqual(value, _displayedValue))
	{
		_owner->Edit(_id, value);
	}
}

void UTimeOfDaySettingsWidget::AddButton(UVerticalBox& parent, FName const id, FString const& label)
{
	TObjectPtr<UButton> const button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), id);
	button->SetBackgroundColor(FLinearColor(0.05F, 0.1F, 0.16F));
	auto style = button->GetStyle();
	style.NormalPadding = FMargin(8, 7);
	style.PressedPadding = FMargin(8, 7);
	button->SetStyle(style);
	TObjectPtr<UTextBlock> const text = Text(*WidgetTree, label);
	text->SetAutoWrapText(false);
	text->SetJustification(ETextJustify::Center);
	button->SetContent(text);
	parent.AddChildToVerticalBox(button)->SetPadding(FMargin(0, 3));
	TObjectPtr<UTODControlBinding> const binding = NewObject<UTODControlBinding>(this);
	binding->_owner = this;
	binding->_id = id;
	button->OnClicked.AddDynamic(binding, &UTODControlBinding::Click);
	_bindings.Add(binding);
}

void UTimeOfDaySettingsWidget::AddSetting(UVerticalBox& parent, FName const id, FString const& label, float const minimum, float const maximum, float const step)
{
	parent.AddChildToVerticalBox(Text(*WidgetTree, label))->SetPadding(FMargin(0, 10, 0, 4));
	FString explanation = TEXT("현재 시각을 즉시 이동합니다. A/B 비교에 같은 시각을 사용합니다.");
	for (auto const& setting : GetTODSettings())
	{
		if (setting._id == id)
		{
			explanation = setting._description;
			break;
		}
	}
	TObjectPtr<UTextBlock> const description = Text(*WidgetTree, explanation, 12);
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
	TObjectPtr<UHorizontalBox> const row = WidgetTree->ConstructWidget<UHorizontalBox>();
	parent.AddChildToVerticalBox(row)->SetPadding(FMargin(0, 0, 0, 6));
	TObjectPtr<USlider> const slider = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass(), FName(*(id.ToString() + TEXT("Slider"))));
	slider->SetMinValue(minimum);
	slider->SetMaxValue(maximum);
	slider->SetStepSize(step);
	slider->SetSliderHandleColor(FLinearColor(0.95F, 0.75F, 0.25F));
	TObjectPtr<UHorizontalBoxSlot> const sliderSlot = row->AddChildToHorizontalBox(slider);
	sliderSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	sliderSlot->SetVerticalAlignment(VAlign_Center);
	sliderSlot->SetPadding(FMargin(0, 0, 14, 0));
	TObjectPtr<USpinBox> const number = WidgetTree->ConstructWidget<USpinBox>(USpinBox::StaticClass(), FName(*(id.ToString() + TEXT("Number"))));
	number->SetMinValue(minimum);
	number->SetMaxValue(maximum);
	number->SetMinSliderValue(minimum);
	number->SetMaxSliderValue(maximum);
	number->SetDelta(step);
	number->SetMinDesiredWidth(100);
	number->SetFont(TODFont(15));
	number->SetForegroundColor(FLinearColor(0.95F, 0.88F, 0.68F));
	auto numberStyle = number->GetWidgetStyle();
	FSlateBrush inputBrush;
	inputBrush.DrawAs = ESlateBrushDrawType::Box;
	inputBrush.TintColor = FLinearColor(0.015F, 0.035F, 0.065F);
	numberStyle.SetBackgroundBrush(inputBrush).SetActiveBackgroundBrush(inputBrush).SetHoveredBackgroundBrush(inputBrush);
	numberStyle.SetActiveFillBrush(inputBrush).SetInactiveFillBrush(inputBrush).SetHoveredFillBrush(inputBrush);
	number->SetWidgetStyle(numberStyle);
	number->SetMaxFractionalDigits(step < 1 ? 2 : 0);
	row->AddChildToHorizontalBox(number);
	TObjectPtr<UTODControlBinding> const binding = NewObject<UTODControlBinding>(this);
	binding->_owner = this;
	binding->_id = id;
	binding->_number = number;
	binding->_slider = slider;
	number->OnValueChanged.AddDynamic(binding, &UTODControlBinding::NumberChanged);
	slider->OnValueChanged.AddDynamic(binding, &UTODControlBinding::SliderChanged);
	if (id == TEXT("WaterEnabled") || id == TEXT("WaterCharacter") || id == TEXT("WaterDepthEnabled"))
	{
		slider->SetVisibility(ESlateVisibility::Collapsed);
		number->SetVisibility(ESlateVisibility::Collapsed);
		binding->_toggle = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass(),FName(*(id.ToString()+TEXT("Toggle"))));
		binding->_toggle->SetContent(Text(*WidgetTree,TEXT("사용"),14));
		row->AddChildToHorizontalBox(binding->_toggle);
		binding->_toggle->OnCheckStateChanged.AddDynamic(binding,&UTODControlBinding::ToggleChanged);
	}
	_bindings.Add(binding);
}

void UTimeOfDaySettingsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(false);
	TObjectPtr<UBorder> const border = WidgetTree->ConstructWidget<UBorder>();
	WidgetTree->RootWidget = border;
	border->SetBrushColor(FLinearColor(0.012F, 0.022F, 0.04F, 0.98F));
	border->SetPadding(FMargin(18));
	TObjectPtr<UVerticalBox> const body = WidgetTree->ConstructWidget<UVerticalBox>();
	border->SetContent(body);
	TObjectPtr<UHorizontalBox> const heading = WidgetTree->ConstructWidget<UHorizontalBox>();
	body->AddChildToVerticalBox(heading);
	heading->AddChildToHorizontalBox(Text(*WidgetTree, TEXT("환경 · TOD 설정"), 23))->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TObjectPtr<UVerticalBox> const closeBox = WidgetTree->ConstructWidget<UVerticalBox>();
	heading->AddChildToHorizontalBox(closeBox);
	AddButton(*closeBox, TEXT("Close"), TEXT("닫기"));
	body->AddChildToVerticalBox(Text(*WidgetTree, TEXT("레벨: ") + UGameplayStatics::GetCurrentLevelName(this, true), 12));
	TObjectPtr<UHorizontalBox> const tabs = WidgetTree->ConstructWidget<UHorizontalBox>();
	body->AddChildToVerticalBox(tabs)->SetPadding(FMargin(0, 8));
	for (auto const& pair : TArray<TPair<FName, FString>>{{TEXT("TimeTab"), TEXT("시간")}, {TEXT("LightTab"), TEXT("조명·분위기")}, {TEXT("WeatherTab"), TEXT("날씨")}, {TEXT("ProfileTab"), TEXT("파일")}})
	{
		TObjectPtr<UVerticalBox> const column = WidgetTree->ConstructWidget<UVerticalBox>();
		tabs->AddChildToHorizontalBox(column)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		AddButton(*column, pair.Key, pair.Value);
	}
	TObjectPtr<UHorizontalBox> const compare = WidgetTree->ConstructWidget<UHorizontalBox>();
	body->AddChildToVerticalBox(compare);
	for (auto const& pair : TArray<TPair<FName, FString>>{{TEXT("Default"), TEXT("A 패키지 기본")}, {TEXT("Candidate"), TEXT("B 조정값")}})
	{
		TObjectPtr<UVerticalBox> const column = WidgetTree->ConstructWidget<UVerticalBox>();
		compare->AddChildToHorizontalBox(column)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		AddButton(*column, pair.Key, pair.Value);
	}
	_defaultButton = CastChecked<UButton>(WidgetTree->FindWidget(TEXT("Default")));
	_candidateButton = CastChecked<UButton>(WidgetTree->FindWidget(TEXT("Candidate")));
	_lock = WidgetTree->ConstructWidget<UCheckBox>();
	_lock->SetContent(Text(*WidgetTree, TEXT("비교 시 같은 시각 유지"), 13));
	_lock->SetIsChecked(false);
	_lock->OnCheckStateChanged.AddDynamic(this, &UTimeOfDaySettingsWidget::LockChanged);
	body->AddChildToVerticalBox(_lock)->SetPadding(FMargin(0, 6));
	_clockLabel = Text(*WidgetTree, TEXT(""), 24);
	body->AddChildToVerticalBox(_clockLabel)->SetPadding(FMargin(0, 6));
	_pages = WidgetTree->ConstructWidget<UWidgetSwitcher>();
	body->AddChildToVerticalBox(_pages)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	for (int32 page = 0; page < 4; ++page)
	{
		TObjectPtr<UScrollBox> const scroll = WidgetTree->ConstructWidget<UScrollBox>();
		_pages->AddChild(scroll);
		TObjectPtr<UVerticalBox> const content = WidgetTree->ConstructWidget<UVerticalBox>();
		scroll->AddChild(content);
		if (page == 0)
		{
			AddSetting(*content, TEXT("PreviewHour"), TEXT("현재 시각 (0~24시)"), 0, 23.99F, 0.05F);
			TObjectPtr<UHorizontalBox> const times = WidgetTree->ConstructWidget<UHorizontalBox>();
			content->AddChildToVerticalBox(times);
			for (auto const& pair : TArray<TPair<FName, FString>>{{TEXT("Dawn"), TEXT("새벽")}, {TEXT("Noon"), TEXT("낮")}, {TEXT("Dusk"), TEXT("노을")}, {TEXT("Night"), TEXT("밤")}})
			{
				TObjectPtr<UVerticalBox> const column = WidgetTree->ConstructWidget<UVerticalBox>();
				times->AddChildToHorizontalBox(column)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				AddButton(*column, pair.Key, pair.Value);
			}
			AddButton(*content, TEXT("Play"), TEXT("시간 재생 / 일시정지"));
			content->AddChildToVerticalBox(Text(*WidgetTree, TEXT("시각 이동은 A/B 공통입니다. 시작 시각은 다음 실행의 후보값이며 아래 버튼으로 미리 봅니다."), 12));
		}
		if (page < 3)
		{
			if (page == 2)
            {
                TObjectPtr<UHorizontalBox> const choices = WidgetTree->ConstructWidget<UHorizontalBox>();
                content->AddChildToVerticalBox(choices);
                for (auto const& pair : TArray<TPair<FName, FString>>{{TEXT("ClearWeather"), TEXT("맑음")}, {TEXT("RainWeather"), TEXT("비")}, {TEXT("SnowWeather"), TEXT("눈")}})
                {
                    TObjectPtr<UVerticalBox> const column = WidgetTree->ConstructWidget<UVerticalBox>();
                    choices->AddChildToHorizontalBox(column)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
                    AddButton(*column, pair.Key, pair.Value);
                }
                content->AddChildToVerticalBox(Text(*WidgetTree, TEXT("날씨는 서서히 전환됩니다. A/B 비교와 내보내기에 날씨 설정도 포함됩니다."), 12));
            }
			if (page == 1)
			{
				AddColorSettings(*content);
			}
			TObjectPtr<UVerticalBox> groupContent = content;
			FString previousGroup;
			for (auto const& setting : GetTODSettings())
			{
				if (setting._id == TEXT("WeatherMode"))
                {
                    continue;
                }
				if ((page == 0 && setting._group != TEXT("시간")) || (page == 1 && (setting._group == TEXT("시간") || setting._group == TEXT("날씨"))) || (page == 2 && setting._group != TEXT("날씨")))
				{
					continue;
				}
				if (page == 1 && previousGroup != setting._group)
				{
					TObjectPtr<UExpandableArea> const group = WidgetTree->ConstructWidget<UExpandableArea>();
					group->SetContentForSlot(TEXT("Header"), Text(*WidgetTree, setting._group, 16));
					groupContent = WidgetTree->ConstructWidget<UVerticalBox>();
					group->SetContentForSlot(TEXT("Body"), groupContent);
					group->SetIsExpanded(false);
					group->SetBorderColor(FSlateColor(FLinearColor(.025F, .045F, .07F)));
					group->SetHeaderPadding(FMargin(6));
					content->AddChildToVerticalBox(group)->SetPadding(FMargin(0, 6));
					previousGroup = setting._group;
				}
                if (page == 2 && setting._id == TEXT("WaterEnabled"))
                {
                    TObjectPtr<UExpandableArea> const group = WidgetTree->ConstructWidget<UExpandableArea>();
                    group->SetContentForSlot(TEXT("Header"),Text(*WidgetTree,TEXT("수면 · 물튀김"),16));
                    groupContent = WidgetTree->ConstructWidget<UVerticalBox>();
                    group->SetContentForSlot(TEXT("Body"),groupContent);
                    group->SetIsExpanded(true);
                    group->SetHeaderPadding(FMargin(6));
                    content->AddChildToVerticalBox(group)->SetPadding(FMargin(0,10));
                }
				AddSetting(*groupContent, setting._id, setting._label, setting._minimum, setting._maximum, setting._step);
			}
			if (page == 2)
            {
                AddWadingSettings(*content);
            }
			if (page == 0)
			{
				AddButton(*content, TEXT("StartPreview"), TEXT("선택한 시작 시각으로 이동"));
			}
		}
		else
		{
			content->AddChildToVerticalBox(Text(*WidgetTree, TEXT("현재 레벨의 연출 설정을 JSON으로 전달합니다. 다른 레벨에서도 불러올 수 있으며 환경 액터 연결은 별도입니다."), 14));
			_diagnostics = Text(*WidgetTree, TEXT(""), 13);
			content->AddChildToVerticalBox(_diagnostics)->SetPadding(FMargin(0, 16));
			AddButton(*content, TEXT("Undo"), TEXT("초기화·불러오기 되돌리기"));
		}
	}
	_selectionLabel = Text(*WidgetTree, TEXT(""), 13);
	body->AddChildToVerticalBox(_selectionLabel)->SetPadding(FMargin(0, 8, 0, 3));
	TObjectPtr<UHorizontalBox> const files = WidgetTree->ConstructWidget<UHorizontalBox>();
	body->AddChildToVerticalBox(files);
	for (auto const& pair : TArray<TPair<FName, FString>>{{TEXT("Export"), TEXT("내보내기")}, {TEXT("Import"), TEXT("불러오기")}})
	{
		TObjectPtr<UVerticalBox> const column = WidgetTree->ConstructWidget<UVerticalBox>();
		files->AddChildToHorizontalBox(column)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		AddButton(*column, pair.Key, pair.Value);
	}
	AddButton(*body, TEXT("Reset"), TEXT("B를 기본값으로 초기화"));
	_status = Text(*WidgetTree, TEXT("패키지 기본값은 변경되지 않습니다."), 12);
	body->AddChildToVerticalBox(_status);
}

void UTimeOfDaySettingsWidget::SetController(ATimeOfDayController& controller)
{
	_controller = &controller;
	_candidate = controller.GetSettings();
	Refresh();
}

void UTimeOfDaySettingsWidget::LockChanged(bool const checked)
{
	if (checked && IsValid(_controller) && IsValid(_controller->GetClock()))
	{
		_controller->GetClock()->SetPaused(true);
	}
	Refresh();
}

void UTimeOfDaySettingsWidget::Status(FString const& text)
{
	_status->SetText(FText::FromString(text));
}

void UTimeOfDaySettingsWidget::Edit(FName const id, float const value)
{
	if (_refreshing || !IsValid(_controller) || !IsValid(_controller->GetClock()))
	{
		return;
	}
	if (id == TEXT("PreviewHour"))
	{
		_controller->GetClock()->SetHour(value);
		_controller->RequestSkyRefresh();
		_controller->GetClock()->SetPaused(true);
		_lock->SetIsChecked(true);
		_controller->ApplyEnvironment();
		Refresh();
		return;
	}
	auto values = _controller->GetSettings();
	values.FindOrAdd(id) = (id == TEXT("WeatherMode") || id == TEXT("WeatherQuality") || id == TEXT("WeatherShelter") || id == TEXT("WaterEnabled") || id == TEXT("WaterCharacter") || id == TEXT("WaterDepthEnabled")) ? FMath::RoundToFloat(value) : value;
	FString error;
	if (_controller->ApplySettings(values, error))
	{
		_candidate = MoveTemp(values);
		_defaultSelected = false;
		Status(TEXT("B 조정값에 적용했습니다. 전달하려면 내보내기를 사용하세요."));
	}
	else
	{
		Status(error);
	}
	Refresh();
}

void UTimeOfDaySettingsWidget::Execute(FName const action)
{
	if (IsValid(_colorPicker))
	{
		_colorPicker->Finish(false);
	}
	if (action == TEXT("Close"))
	{
		_closeRequested.ExecuteIfBound();
		return;
	}
	if (!IsValid(_controller) || !IsValid(_controller->GetClock()))
	{
		Status(TEXT("이 레벨에는 연결된 TOD 제어기가 없습니다."));
		return;
	}
	auto const clock = _controller->GetClock();
	FString error;
	if (action == TEXT("DawnColors") || action == TEXT("DuskColors"))
	{
		_colorPhase = action == TEXT("DawnColors") ? TEXT("Dawn") : TEXT("Dusk");
	}
	else if (action == TEXT("ColorTimePreview"))
	{
		Edit(TEXT("PreviewHour"), _controller->GetSettings()[_colorPhase == TEXT("Dawn") ? TEXT("Sunrise") : TEXT("Sunset")]
			+ (_colorPhase == TEXT("Dawn") ? .25F : -.25F));
	}
	else if (action.ToString().StartsWith(TEXT("ColorEdit")))
	{
		OpenColor(FName(*action.ToString().RightChop(9)));
	}
	else if (action == TEXT("ClearWeather") || action == TEXT("RainWeather") || action == TEXT("SnowWeather"))
    {
        Edit(TEXT("WeatherMode"), action == TEXT("ClearWeather") ? 0 : action == TEXT("RainWeather") ? 1 : 2);
    }
    else if (action == TEXT("TimeTab") || action == TEXT("LightTab") || action == TEXT("WeatherTab") || action == TEXT("ProfileTab"))
	{
		_pages->SetActiveWidgetIndex(action == TEXT("TimeTab") ? 0 : (action == TEXT("LightTab") ? 1 : action == TEXT("WeatherTab") ? 2 : 3));
	}
	else if (action == TEXT("Default") || action == TEXT("Candidate"))
	{
		_defaultSelected = action == TEXT("Default");
		_controller->ApplySettings(_defaultSelected ? _controller->GetDefaults() : _candidate, error);
		if (_lock->IsChecked())
		{
			clock->SetPaused(true);
		}
	}
	else if (action == TEXT("Reset"))
	{
		_undo = _candidate;
		_undoDefault = _defaultSelected;
		_candidate = _controller->GetDefaults();
		_defaultSelected = false;
		_controller->ApplySettings(_candidate, error);
		Status(TEXT("B를 초기화했습니다. 프로파일 탭에서 되돌릴 수 있습니다."));
	}
	else if (action == TEXT("Undo") && !_undo.IsEmpty())
	{
		_candidate = _undo;
		_defaultSelected = _undoDefault;
		_undo.Reset();
		_controller->ApplySettings(_defaultSelected ? _controller->GetDefaults() : _candidate, error);
		Status(TEXT("이전 설정을 복구했습니다."));
	}
	else if (action == TEXT("Play"))
	{
		clock->SetPaused(!clock->IsPaused());
		if (!clock->IsPaused())
		{
			_lock->SetIsChecked(false);
		}
	}
	else if (action == TEXT("Dawn") || action == TEXT("Noon") || action == TEXT("Dusk") || action == TEXT("Night") || action == TEXT("StartPreview"))
	{
		auto const hour = action == TEXT("Dawn") ? 5.5F : (action == TEXT("Noon") ? 14.0F : (action == TEXT("Dusk") ? 17.5F : (action == TEXT("Night") ? 21.0F : _controller->GetSettings()[TEXT("StartHour")])));
		Edit(TEXT("PreviewHour"), hour);
	}
	else if (action == TEXT("Export") || action == TEXT("Import"))
	{
		FString path;
		if (FCameraSettingsPreset::ChooseFile(action == TEXT("Export"), path, error, TEXT("TOD"), TEXT("TODPresets")))
		{
			auto const success = action == TEXT("Export") ? ExportPreset(path, error) : ImportPreset(path, error);
			Status(success ? (action == TEXT("Export") ? TEXT("현재 선택한 A/B 설정을 내보냈습니다.") : TEXT("파일을 B 조정값으로 불러왔습니다.")) : error);
		}
		else if (!error.IsEmpty())
		{
			Status(error);
		}
	}
	Refresh();
}

bool UTimeOfDaySettingsWidget::ExportPreset(FString const& path, FString& error) const
{
	return IsValid(_controller) && _controller->SavePreset(path, _controller->GetSettings(), error);
}

bool UTimeOfDaySettingsWidget::ImportPreset(FString const& path, FString& error)
{
	TMap<FName, float> values;
	if (!IsValid(_controller) || !_controller->LoadPreset(path, values, error) || !_controller->ApplySettings(values, error))
	{
		return false;
	}
	_undo = _candidate;
	_undoDefault = _defaultSelected;
	_candidate = MoveTemp(values);
	_defaultSelected = false;
	Refresh();
	return true;
}

void UTimeOfDaySettingsWidget::Refresh()
{
	if (!IsValid(_controller) || _controller->GetSettings().IsEmpty())
	{
		return;
	}
	_refreshing = true;
	if (_candidate.IsEmpty())
	{
		_candidate = _controller->GetSettings();
	}
	auto const clock = _controller->GetClock();
	auto const hour = clock->GetHour();
	auto const minutes = FMath::FloorToInt(hour * 60) % 1440;
	_clockLabel->SetText(FText::FromString(FString::Printf(TEXT("%02d:%02d  · %s"), minutes / 60, minutes % 60, clock->IsPaused() ? TEXT("일시정지") : TEXT("재생 중"))));
	_selectionLabel->SetText(FText::FromString(_defaultSelected ? TEXT("화면·내보낼 설정: A 패키지 기본") : TEXT("화면·내보낼 설정: B 조정값")));
	_defaultButton->SetBackgroundColor(_defaultSelected ? FLinearColor(0.8F, 0.55F, 0.12F) : FLinearColor(0.05F, 0.1F, 0.16F));
	_candidateButton->SetBackgroundColor(!_defaultSelected ? FLinearColor(0.8F, 0.55F, 0.12F) : FLinearColor(0.05F, 0.1F, 0.16F));
	int32 tabIndex = 0;
	for (auto const name : {TEXT("TimeTab"), TEXT("LightTab"), TEXT("WeatherTab"), TEXT("ProfileTab")})
	{
		TObjectPtr<UButton> const tab = CastChecked<UButton>(WidgetTree->FindWidget(FName(name)));
		tab->SetBackgroundColor(tabIndex++ == _pages->GetActiveWidgetIndex() ? FLinearColor(0.6F, 0.4F, 0.1F) : FLinearColor(0.05F, 0.1F, 0.16F));
	}
	_diagnostics->SetText(FText::FromString(_controller->GetDiagnostics() + TEXT("\n단독 실행 환경 미리보기입니다. 전투·보상 규칙은 변경하지 않습니다.")));
	for (auto const& binding : _bindings)
	{
		if (IsValid(binding->_number))
		{
			auto const value = binding->_id == TEXT("PreviewHour") ? static_cast<float>(hour) : _controller->GetSettings()[binding->_id];
			binding->_displayedValue = value;
			binding->_number->SetValue(value);
			binding->_slider->SetValue(value);
			if (IsValid(binding->_toggle))
			{
				binding->_toggle->SetIsChecked(value>.5F);
			}
		}
	}
    for (auto const& pair : TArray<TPair<FName, int32>>{{TEXT("ClearWeather"),0},{TEXT("RainWeather"),1},{TEXT("SnowWeather"),2}})
    {
        TObjectPtr<UButton> const button = CastChecked<UButton>(WidgetTree->FindWidget(pair.Key));
        button->SetBackgroundColor(FMath::RoundToInt(_controller->GetSettings()[TEXT("WeatherMode")]) == pair.Value ? FLinearColor(.6F,.4F,.1F) : FLinearColor(.05F,.1F,.16F));
    }
	RefreshColors();
	_refreshing = false;
}

void UTimeOfDaySettingsWidget::NativeTick(FGeometry const& geometry, float const deltaSeconds)
{
	Super::NativeTick(geometry, deltaSeconds);
	_refreshElapsed += deltaSeconds;
	if (_refreshElapsed > 0.25F && !GameplayInput::IsEditingText())
	{
		_refreshElapsed = 0;
		Refresh();
	}
}
