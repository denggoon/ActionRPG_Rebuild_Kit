#include "CameraSettingsWidget.h"
#include "TestLevelCharacter.h"
#include "CameraSettingsPreset.h"
#include "Misc/Paths.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/ExpandableArea.h"
#include "Components/Slider.h"
#include "Components/SpinBox.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/TextBlock.h"
#include "Engine/Font.h"
#include "Widgets/Input/SComboBox.h"

namespace
{
	FSlateFontInfo CameraFont(int32 const size)
	{
		TObjectPtr<UFont> const font = LoadObject<UFont>(nullptr, TEXT("/Game/UI/Fonts/F_NanumGothic.F_NanumGothic"));
		return FSlateFontInfo(font, size);
	}
	TObjectPtr<UTextBlock> Label(UWidgetTree& tree, FName const name, FString const& text, int32 const size = 16)
	{
		TObjectPtr<UTextBlock> const label = tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), name);
		label->SetText(FText::FromString(text));
		label->SetFont(CameraFont(size));
		label->SetColorAndOpacity(FLinearColor(0.91F, 0.77F, 0.4F));
		return label;
	}
}

void UCameraSettingsWidget::BuildDefaultLayout()
{
	TObjectPtr<UCanvasPanel> const root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CameraSettingsRoot"));
	WidgetTree->RootWidget = root;
	TObjectPtr<UBorder> const border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("SettingsBackground"));
	border->SetBrushColor(FLinearColor(0.012F, 0.022F, 0.04F, 0.98F));
	border->SetPadding(FMargin(20));
	TObjectPtr<UCanvasPanelSlot> const bodySlot = root->AddChildToCanvas(border);
	bodySlot->SetAnchors(FAnchors(0, 0, 0, 1));
	bodySlot->SetOffsets(FMargin(0, 0, _panelWidth, 0));
	TObjectPtr<UVerticalBox> const body = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("SettingsBody"));
	border->SetContent(body);
	body->AddChildToVerticalBox(Label(*WidgetTree, TEXT("SettingsTitle"), TEXT("카메라 설정"), 24));
	TObjectPtr<UTextBlock> const hint = Label(*WidgetTree, TEXT("SettingsHint"), TEXT("값을 바꾸면 즉시 B에 적용됩니다.\nA는 비교용이며 B의 조정값을 보관합니다."), 13);
	hint->SetAutoWrapText(true);
	body->AddChildToVerticalBox(hint)->SetPadding(FMargin(0, 10, 0, 14));
	TObjectPtr<UScrollBox> const scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("SettingsScroll"));
	body->AddChildToVerticalBox(scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TObjectPtr<UHorizontalBox> const compare = WidgetTree->ConstructWidget<UHorizontalBox>();
	body->InsertChildAt(2, compare);
	for (auto const& name : {TEXT("CameraDefault"), TEXT("CameraCandidate")})
	{
		TObjectPtr<UButton> const button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), FName(name));
		button->SetBackgroundColor(FLinearColor(0.07F, 0.14F, 0.22F));
		button->SetContent(Label(*WidgetTree, FName(*(FString(name) + TEXT("Label"))), FString(name) == TEXT("CameraDefault") ? TEXT("A 기본값 보기") : TEXT("B 조정값 보기"), 15));
		compare->AddChildToHorizontalBox(button)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	TObjectPtr<UTextBlock> const comparisonState = Label(*WidgetTree, TEXT("CameraComparisonState"), TEXT(""), 12);
	comparisonState->SetAutoWrapText(true);
	body->InsertChildAt(3, comparisonState);
	TObjectPtr<UTextBlock> const readout = Label(*WidgetTree, TEXT("CameraReadout"), TEXT(""), 12);
	readout->SetAutoWrapText(true);
	body->InsertChildAt(4, readout);
	TMap<FString, TObjectPtr<UVerticalBox>> groups;
	TObjectPtr<UVerticalBox> groupBody;
	for (auto const& setting : GetCameraSettings())
	{
		if (!groups.Contains(setting._group))
		{
			TObjectPtr<UTextBlock> const group = Label(*WidgetTree, FName(*(setting._id.ToString() + TEXT("Group"))), setting._group, 19);
			TObjectPtr<UExpandableArea> const area = WidgetTree->ConstructWidget<UExpandableArea>(UExpandableArea::StaticClass(), FName(*(setting._id.ToString() + TEXT("Section"))));
			area->SetHeaderPadding(FMargin(0, 10, 0, 8));
			area->SetBorderColor(FLinearColor::Transparent);
			area->SetContentForSlot(TEXT("Header"), group);
			groupBody = WidgetTree->ConstructWidget<UVerticalBox>();
			area->SetContentForSlot(TEXT("Body"), groupBody);
			area->SetIsExpanded(setting._id == TEXT("Zoom") || setting._id == TEXT("AutoAngle"));
			scroll->AddChild(area);
			groups.Add(setting._group, groupBody);
			if (setting._id == TEXT("CollisionEnabled"))
			{
				groupBody->AddChildToVerticalBox(Label(*WidgetTree, TEXT("CharacterCameraProtection"), TEXT("PC 내부 진입 방지 · 항상 적용"), 12));
			}
		}
		groupBody = groups[setting._group];
		TObjectPtr<UVerticalBox> const row = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName(*(setting._id.ToString() + TEXT("Row"))));
		groupBody->AddChildToVerticalBox(row);
		row->AddChildToVerticalBox(Label(*WidgetTree, FName(*(setting._id.ToString() + TEXT("Label"))), setting._label))->SetPadding(FMargin(0, 12, 0, 6));
		TObjectPtr<UHorizontalBox> const controls = WidgetTree->ConstructWidget<UHorizontalBox>();
		row->AddChildToVerticalBox(controls)->SetPadding(FMargin(0, 0, 0, 12));
		TObjectPtr<USlider> const slider = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass(), FName(*(setting._id.ToString() + TEXT("Slider"))));
		slider->SetStepSize(setting._step / (setting._maximum - setting._minimum));
		slider->SetSliderHandleColor(FLinearColor(0.91F, 0.77F, 0.4F));
		TObjectPtr<UHorizontalBoxSlot> const sliderSlot = controls->AddChildToHorizontalBox(slider);
		sliderSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		sliderSlot->SetVerticalAlignment(VAlign_Center);
		sliderSlot->SetPadding(FMargin(0, 0, 14, 0));
		TObjectPtr<USpinBox> const number = WidgetTree->ConstructWidget<USpinBox>(USpinBox::StaticClass(), FName(*(setting._id.ToString() + TEXT("Number"))));
		number->SetMinValue(setting._minimum);
		number->SetMaxValue(setting._maximum);
		number->SetMinSliderValue(setting._minimum);
		number->SetMaxSliderValue(setting._maximum);
		number->SetDelta(setting._step);
		number->SetMinDesiredWidth(100);
		number->SetFont(CameraFont(15));
		number->SetForegroundColor(FLinearColor(0.91F, 0.88F, 0.8F));
		auto numberStyle = number->GetWidgetStyle();
		FSlateBrush inputBrush;
		inputBrush.DrawAs = ESlateBrushDrawType::Box;
		inputBrush.TintColor = FLinearColor(0.015F, 0.035F, 0.065F);
		numberStyle.SetBackgroundBrush(inputBrush).SetActiveBackgroundBrush(inputBrush).SetHoveredBackgroundBrush(inputBrush);
		numberStyle.SetActiveFillBrush(inputBrush).SetInactiveFillBrush(inputBrush).SetHoveredFillBrush(inputBrush);
		number->SetWidgetStyle(numberStyle);
		number->SetMaxFractionalDigits(setting._step < 1 ? 2 : 0);
		controls->AddChildToHorizontalBox(number);
		auto const choices = GetCameraSettingChoices(setting._id);
		if (!choices.IsEmpty())
		{
			slider->SetVisibility(ESlateVisibility::Collapsed);
			number->SetVisibility(ESlateVisibility::Collapsed);
			TObjectPtr<UCameraChoiceBox> const choice = WidgetTree->ConstructWidget<UCameraChoiceBox>(UCameraChoiceBox::StaticClass(), FName(*(setting._id.ToString() + TEXT("Choice"))));
			for (auto const& option : choices)
			{
				choice->AddOption(option);
			}
			choice->SetSelectedIndex(0);
			choice->SetContentPadding(FMargin(10, 5));
			controls->AddChildToHorizontalBox(choice)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			if (setting._id == TEXT("DragYawLock") || setting._id == TEXT("DragPitchLock") || setting._id == TEXT("CollisionEnabled") || setting._id == TEXT("OcclusionFade")
				|| setting._id == TEXT("OcclusionZone") || setting._id == TEXT("OcclusionSilhouette") || setting._id == TEXT("OcclusionAvoid") || setting._id == TEXT("RecoveryHighView"))
			{
				choice->SetVisibility(ESlateVisibility::Collapsed);
				TObjectPtr<UCheckBox> const toggle = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass(), FName(*(setting._id.ToString() + TEXT("Toggle"))));
				toggle->SetContent(Label(*WidgetTree, NAME_None, TEXT("사용"), 14));
				controls->AddChildToHorizontalBox(toggle);
			}
		}
	}
    TObjectPtr<UVerticalBox> const displayRow = CastChecked<UVerticalBox>(WidgetTree->FindWidget(TEXT("OcclusionDisplayRow")));
    auto const displayHint = Label(*WidgetTree, TEXT("OcclusionDisplayHint"), TEXT(""), 12);
    displayHint->SetAutoWrapText(true);
    displayRow->AddChildToVerticalBox(displayHint);
    for (auto const& id : {TEXT("DragYawLock"),TEXT("DragPitchLock")})
    {
        auto const key=FString(id);
        TObjectPtr<UVerticalBox> const row=CastChecked<UVerticalBox>(WidgetTree->FindWidget(FName(*(key+TEXT("Row")))));
        TObjectPtr<UTextBlock> const label=CastChecked<UTextBlock>(WidgetTree->FindWidget(FName(*(key+TEXT("Label")))));
        TObjectPtr<UCheckBox> const checkbox=CastChecked<UCheckBox>(WidgetTree->FindWidget(FName(*(key+TEXT("Toggle")))));
        label->RemoveFromParent();
        checkbox->RemoveFromParent();
        checkbox->ClearChildren();
        row->GetChildAt(0)->SetVisibility(ESlateVisibility::Collapsed);
        TObjectPtr<UHorizontalBox> const header=WidgetTree->ConstructWidget<UHorizontalBox>();
        row->InsertChildAt(0,header);
        TObjectPtr<UHorizontalBoxSlot> const labelSlot=header->AddChildToHorizontalBox(label);
        labelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        labelSlot->SetVerticalAlignment(VAlign_Center);
        TObjectPtr<UHorizontalBoxSlot> const toggleSlot=header->AddChildToHorizontalBox(checkbox);
        toggleSlot->SetVerticalAlignment(VAlign_Center);
        toggleSlot->SetPadding(FMargin(8,8,0,8));
        auto checkboxStyle=checkbox->GetWidgetStyle();
        checkboxStyle.UncheckedImage.ImageSize=FVector2D(24);
        checkboxStyle.UncheckedHoveredImage.ImageSize=FVector2D(24);
        checkboxStyle.UncheckedPressedImage.ImageSize=FVector2D(24);
        checkboxStyle.CheckedImage.ImageSize=FVector2D(24);
        checkboxStyle.CheckedHoveredImage.ImageSize=FVector2D(24);
        checkboxStyle.CheckedPressedImage.ImageSize=FVector2D(24);
        checkboxStyle.CheckedImage.TintColor=FLinearColor(.91F,.77F,.4F);
        checkbox->SetWidgetStyle(checkboxStyle);
    }
    auto const note=Label(*WidgetTree,TEXT("DragLockNote"),TEXT("현재 각도 유지 · 줌과 자동 연출은 별도 적용"),11);
    note->SetColorAndOpacity(FLinearColor(.72F,.77F,.82F));
    groups[TEXT("입력과 각도 제한")]->InsertChildAt(2,note);
	TObjectPtr<UButton> const reset = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ResetCamera"));
	reset->SetContent(Label(*WidgetTree, TEXT("ResetCameraLabel"), TEXT("기본값 복원")));
	FSlateBrush buttonBrush;
	buttonBrush.DrawAs = ESlateBrushDrawType::Box;
	buttonBrush.TintColor = FLinearColor(0.035F, 0.07F, 0.12F);
	auto buttonStyle = reset->GetStyle();
	buttonStyle.SetNormal(buttonBrush).SetHovered(buttonBrush).SetPressed(buttonBrush);
	reset->SetStyle(buttonStyle);
	body->AddChildToVerticalBox(reset)->SetPadding(FMargin(0, 14, 0, 0));
	TObjectPtr<UButton> const toggle = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ToggleCameraSettings"));
	toggle->SetBackgroundColor(FLinearColor(0.035F, 0.06F, 0.1F));
	toggle->SetStyle(buttonStyle);
	toggle->SetContent(Label(*WidgetTree, TEXT("SettingsArrow"), TEXT("▶"), 24));
	TObjectPtr<UCanvasPanelSlot> const toggleSlot = root->AddChildToCanvas(toggle);
	toggleSlot->SetAnchors(FAnchors(0, 0.5F));
	toggleSlot->SetAlignment(FVector2D(0, 0.5F));
	toggleSlot->SetPosition(FVector2D(_panelWidth, 0));
	toggleSlot->SetSize(FVector2D(_handleWidth, 170));
	AddSettingDescriptions(*WidgetTree);
	AddFileControls(*WidgetTree);
	TObjectPtr<UButton> const undo = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("UndoCamera"));
	undo->SetStyle(buttonStyle);
	undo->SetContent(Label(*WidgetTree, TEXT("UndoCameraLabel"), TEXT("복원·불러오기 되돌리기"), 13));
	body->AddChildToVerticalBox(undo)->SetPadding(FMargin(0, 6, 0, 0));
	TObjectPtr<UTextBlock> const footer = Label(*WidgetTree, TEXT("CameraFooter"), TEXT("사용자 프리셋은 재실행 후에도 목록에 남습니다.\n수치 변경은 새로 저장·덮어쓰기로 확정합니다."), 11);
	footer->SetAutoWrapText(true);
	body->AddChildToVerticalBox(footer)->SetPadding(FMargin(0, 6, 0, 0));
	BuildPresetControls();
}

bool UCameraSettingsWidget::AddFileControls(UWidgetTree& tree)
{
	if (IsValid(tree.FindWidget(TEXT("CameraFileActions"))))
	{
		return true;
	}
	TObjectPtr<UButton> const reset = Cast<UButton>(tree.FindWidget(TEXT("ResetCamera")));
	TObjectPtr<UVerticalBox> const body = IsValid(reset) ? Cast<UVerticalBox>(reset->GetParent()) : nullptr;
	if (!IsValid(body))
	{
		return false;
	}
	reset->RemoveFromParent();
	TObjectPtr<UTextBlock> const status = Label(tree, TEXT("CameraFileStatus"), TEXT(""), 12);
	status->SetColorAndOpacity(FLinearColor(0.72F, 0.77F, 0.82F));
	status->SetAutoWrapText(true);
	body->AddChildToVerticalBox(status)->SetPadding(FMargin(0, 6, 0, 6));
	TObjectPtr<UHorizontalBox> const actions = tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CameraFileActions"));
	body->AddChildToVerticalBox(actions)->SetPadding(FMargin(0, 8, 0, 0));
	auto const addButton = [&actions](TObjectPtr<UButton> const button, bool const last)
	{
		TObjectPtr<UHorizontalBoxSlot> const slot = actions->AddChildToHorizontalBox(button);
		slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		slot->SetPadding(FMargin(0, 0, last ? 0 : 8, 0));
	};
	addButton(reset, false);
	for (auto const& name : {TEXT("ExportCamera"), TEXT("ImportCamera")})
	{
		auto const exporting = FString(name) == TEXT("ExportCamera");
		TObjectPtr<UButton> const button = tree.ConstructWidget<UButton>(UButton::StaticClass(), FName(name));
		button->SetStyle(reset->GetStyle());
		button->SetContent(Label(tree, FName(*(FString(name) + TEXT("Label"))), exporting ? TEXT("조정값 내보내기") : TEXT("불러오기"), 13));
		addButton(button, !exporting);
	}
	return true;
}

bool UCameraSettingsWidget::AddSettingDescriptions(UWidgetTree& tree)
{
	for (auto const& setting : GetCameraSettings())
	{
		auto const name = setting._id.ToString() + TEXT("Description");
		if (IsValid(tree.FindWidget(FName(*name))))
		{
			continue;
		}
		TObjectPtr<UVerticalBox> const row = Cast<UVerticalBox>(tree.FindWidget(FName(*(setting._id.ToString() + TEXT("Row")))));
		if (!IsValid(row) || setting._description.IsEmpty())
		{
			return false;
		}
		TObjectPtr<UTextBlock> const label = Label(tree, FName(*name), setting._description, 12);
		label->SetColorAndOpacity(FLinearColor(0.72F, 0.77F, 0.82F));
		label->SetAutoWrapText(false);
		label->SetVisibility(ESlateVisibility::HitTestInvisible);
		TObjectPtr<UScaleBox> const fit = tree.ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), FName(*(name + TEXT("Fit"))));
		fit->SetStretch(EStretch::ScaleToFit);
		fit->SetStretchDirection(EStretchDirection::DownOnly);
		TObjectPtr<UScaleBoxSlot> const content = CastChecked<UScaleBoxSlot>(fit->AddChild(label));
		content->SetHorizontalAlignment(HAlign_Left);
		content->SetVerticalAlignment(VAlign_Center);
		TObjectPtr<UVerticalBoxSlot> const slot = CastChecked<UVerticalBoxSlot>(row->InsertChildAt(1, fit));
		slot->SetPadding(FMargin(0, 0, 0, 8));
		slot->SetHorizontalAlignment(HAlign_Fill);
	}
	return true;
}

void UCameraSettingsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!IsValid(WidgetTree->FindWidget(TEXT("OcclusionDisplayChoice"))))
	{
		// 이전 패널 에셋도 새 항목을 빠뜨리지 않도록 이번 인스턴스의 트리를 만든다.
		WidgetTree = NewObject<UWidgetTree>(this);
		BuildDefaultLayout();
	}
	_arrow = CastChecked<UTextBlock>(WidgetTree->FindWidget(TEXT("SettingsArrow")));
	TObjectPtr<UButton> const toggle = CastChecked<UButton>(WidgetTree->FindWidget(TEXT("ToggleCameraSettings")));
	// 기존 패널 에셋도 외부 손잡이 대신 내부 닫기 버튼을 사용한다.
	TObjectPtr<UCanvasPanelSlot> const closeSlot=CastChecked<UCanvasPanelSlot>(toggle->Slot);
	closeSlot->SetAnchors(FAnchors(0,0));
	closeSlot->SetAlignment(FVector2D::ZeroVector);
	closeSlot->SetPosition(FVector2D(_panelWidth-90,14));
	closeSlot->SetSize(FVector2D(70,34));
	closeSlot->SetZOrder(10);
	_arrow->SetText(FText::FromString(TEXT("닫기")));
	_arrow->SetFont(CameraFont(14));
	toggle->OnClicked.AddDynamic(this, &UCameraSettingsWidget::Toggle);
	TObjectPtr<UButton> const reset = CastChecked<UButton>(WidgetTree->FindWidget(TEXT("ResetCamera")));
	reset->OnClicked.AddDynamic(this, &UCameraSettingsWidget::Reset);
	_fileStatus = CastChecked<UTextBlock>(WidgetTree->FindWidget(TEXT("CameraFileStatus")));
	TObjectPtr<UButton> const exportButton = CastChecked<UButton>(WidgetTree->FindWidget(TEXT("ExportCamera")));
	exportButton->OnClicked.AddDynamic(this, &UCameraSettingsWidget::Export);
	TObjectPtr<UButton> const importButton = CastChecked<UButton>(WidgetTree->FindWidget(TEXT("ImportCamera")));
	importButton->OnClicked.AddDynamic(this, &UCameraSettingsWidget::Import);
	CastChecked<UButton>(WidgetTree->FindWidget(TEXT("CameraDefault")))->OnClicked.AddDynamic(this, &UCameraSettingsWidget::SelectDefault);
	CastChecked<UButton>(WidgetTree->FindWidget(TEXT("CameraCandidate")))->OnClicked.AddDynamic(this, &UCameraSettingsWidget::SelectCandidate);
	CastChecked<UButton>(WidgetTree->FindWidget(TEXT("UndoCamera")))->OnClicked.AddDynamic(this, &UCameraSettingsWidget::Undo);
	for (auto const& setting : GetCameraSettings())
	{
		TObjectPtr<UCameraSettingBinding> const binding = NewObject<UCameraSettingBinding>(this);
		binding->_setting = setting;
		binding->_owner = this;
		binding->_slider = CastChecked<USlider>(WidgetTree->FindWidget(FName(*(setting._id.ToString() + TEXT("Slider")))));
		binding->_number = CastChecked<USpinBox>(WidgetTree->FindWidget(FName(*(setting._id.ToString() + TEXT("Number")))));
		binding->_slider->OnValueChanged.AddDynamic(binding, &UCameraSettingBinding::SliderChanged);
		binding->_number->OnValueChanged.AddDynamic(binding, &UCameraSettingBinding::NumberChanged);
		binding->_choice = Cast<UComboBoxString>(WidgetTree->FindWidget(FName(*(setting._id.ToString() + TEXT("Choice")))));
		binding->_toggle = Cast<UCheckBox>(WidgetTree->FindWidget(FName(*(setting._id.ToString() + TEXT("Toggle")))));
		if (IsValid(binding->_toggle))
		{
			binding->_toggle->OnCheckStateChanged.AddDynamic(binding, &UCameraSettingBinding::ToggleChanged);
		}
		if (IsValid(binding->_choice))
		{
			// 실행 중 추가한 목록은 에셋에 직렬화되지 않으므로 인스턴스마다 채운다.
			binding->_choice->ClearOptions();
			for (auto const& option : GetCameraSettingChoices(setting._id))
			{
				binding->_choice->AddOption(option);
			}
			binding->_choice->OnSelectionChanged.AddDynamic(binding, &UCameraSettingBinding::ChoiceChanged);
		}
		_bindings.Add(binding);
	}
	InitializeNamedPresets();
	RefreshValues();
}

TObjectPtr<ATestLevelCharacter> UCameraSettingsWidget::GetCharacter() const
{
	return Cast<ATestLevelCharacter>(GetOwningPlayerPawn());
}

void UCameraSettingsWidget::NativeTick(FGeometry const& geometry, float const deltaSeconds)
{
	Super::NativeTick(geometry, deltaSeconds);
	if (!_namedPresetsReady)
	{
		InitializeNamedPresets();
	}
	if (!_expanded)
	{
		return;
	}
	_refreshTime += deltaSeconds;
	if (_refreshTime >= 0.1F)
	{
		_refreshTime = 0;
		if (auto const character = GetCharacter(); _viewingDefaults && IsValid(character))
		{
			for (auto const& entry : character->GetCameraDefaults())
			{
				if (!FMath::IsNearlyEqual(character->GetCameraSetting(entry.Key), entry.Value))
				{
					_viewingDefaults = false;
					_candidate = character->CaptureCameraSettings();
					break;
				}
			}
		}
		RefreshValues();
	}
}

void UCameraSettingsWidget::RefreshValues()
{
	RefreshPresetControls();
	for (auto const& binding : _bindings)
	{
		binding->Refresh();
	}
	if (auto const character = GetCharacter(); IsValid(character))
	{
		CastChecked<UTextBlock>(WidgetTree->FindWidget(TEXT("CameraReadout")))->SetText(FText::FromString(character->GetCameraReadout()));
	}
	CastChecked<UTextBlock>(WidgetTree->FindWidget(TEXT("CameraComparisonState")))->SetText(FText::FromString(_viewingDefaults ? TEXT("A 기본값 적용 중 · 수치를 바꾸면 B로 전환됩니다.") : TEXT("B 조정값 적용 중 · A로 비교해도 조정값은 유지됩니다.")));
	CastChecked<UTextBlock>(WidgetTree->FindWidget(TEXT("ExportCameraLabel")))->SetText(FText::FromString(_viewingDefaults ? TEXT("기본값 내보내기") : TEXT("조정값 내보내기")));
	CastChecked<UButton>(WidgetTree->FindWidget(TEXT("UndoCamera")))->SetIsEnabled(_hasUndo);
	CastChecked<UButton>(WidgetTree->FindWidget(TEXT("CameraDefault")))->SetBackgroundColor(_viewingDefaults ? FLinearColor(0.4F, 0.3F, 0.08F) : FLinearColor(0.07F, 0.14F, 0.22F));
	CastChecked<UButton>(WidgetTree->FindWidget(TEXT("CameraCandidate")))->SetBackgroundColor(!_viewingDefaults ? FLinearColor(0.4F, 0.3F, 0.08F) : FLinearColor(0.07F, 0.14F, 0.22F));
}

void UCameraSettingsWidget::SetExpanded(bool const expanded)
{
	if (!expanded && _namedPresetsReady)
	{
		RememberPresetDraft();
		ClosePresetPopup();
	}
	_expanded = expanded;
	_arrow->SetText(FText::FromString(TEXT("닫기")));
}

void UCameraSettingsWidget::Toggle()
{
	_toggleRequested.ExecuteIfBound();
}

void UCameraSettingsWidget::Reset()
{
	if (auto const character = GetCharacter(); IsValid(character))
	{
		RememberPresetUndo();
		_undoCandidate = _viewingDefaults ? _candidate : character->CaptureCameraSettings();
		_undoViewDefaults = _viewingDefaults;
		_hasUndo = true;
		character->ResetCameraSettings();
		_candidate = character->CaptureCameraSettings();
		_viewingDefaults = false;
		RefreshValues();
		SetFileStatus(TEXT("B를 기본값으로 덮어썼습니다. 되돌릴 수 있습니다."));
	}
}

void UCameraSettingsWidget::SetFileStatus(FString const& message, bool const failed)
{
	_fileStatus->SetText(FText::FromString(message));
	_fileStatus->SetColorAndOpacity(failed ? FLinearColor(0.95F, 0.45F, 0.3F) : FLinearColor(0.72F, 0.77F, 0.82F));
}

bool UCameraSettingsWidget::ExportSettings(FString const& path, FString& error)
{
	auto const character = GetCharacter();
	if (!IsValid(character))
	{
		error = TEXT("현재 캐릭터의 카메라 설정을 찾지 못했습니다.");
		return false;
	}
	return FCameraSettingsPreset::Save(path, character->CaptureCameraSettings(), error);
}

bool UCameraSettingsWidget::ImportSettings(FString const& path, FString& error)
{
	TMap<FName, float> values;
	auto const character = GetCharacter();
	if (!IsValid(character))
	{
		error = TEXT("현재 캐릭터의 카메라 설정을 찾지 못했습니다.");
		return false;
	}
	if (!FCameraSettingsPreset::Load(path, values, error))
	{
		return false;
	}
	auto const previous = _viewingDefaults ? _candidate : character->CaptureCameraSettings();
	RememberPresetUndo();
	if (!character->ApplyCameraSettings(values, error))
	{
		return false;
	}
	_undoCandidate = previous;
	_undoViewDefaults = _viewingDefaults;
	_hasUndo = true;
	_candidate = values;
	_viewingDefaults = false;
	RefreshValues();
	return true;
}

void UCameraSettingsWidget::Export()
{
	FString path;
	FString error;
	if (!FCameraSettingsPreset::ChooseFile(true, path, error))
	{
		SetFileStatus(error.IsEmpty() ? TEXT("저장을 취소했습니다.") : error, !error.IsEmpty());
		return;
	}
	auto const saved = ExportSettings(path, error);
	SetFileStatus(saved ? TEXT("저장 완료: ") + FPaths::GetCleanFilename(path) : error, !saved);
}

void UCameraSettingsWidget::Import()
{
	FString path;
	FString error;
	if (!FCameraSettingsPreset::ChooseFile(false, path, error))
	{
		SetFileStatus(error.IsEmpty() ? TEXT("불러오기를 취소했습니다.") : error, !error.IsEmpty());
		return;
	}
	auto const loaded = ImportSettings(path, error);
	SetFileStatus(loaded ? TEXT("적용 완료: ") + FPaths::GetCleanFilename(path) : error, !loaded);
}

void UCameraSettingBinding::SliderChanged(float const value)
{
	auto const range = ValueRange();
	NumberChanged(FMath::Lerp(range.X, range.Y, FMath::Clamp(value, 0.0F, 1.0F)));
}

FVector2D UCameraSettingBinding::ValueRange() const
{
	auto range = FVector2D(_setting._minimum, _setting._maximum);
	if (auto const character = _owner->GetCharacter(); IsValid(character))
	{
		if (_setting._id == TEXT("AngleStart"))
		{
			range.Y = FMath::Min(range.Y, static_cast<double>(character->GetCameraSetting(TEXT("AngleEnd")) - 1));
		}
		else if (_setting._id == TEXT("AngleEnd"))
		{
			range.X = FMath::Max(range.X, static_cast<double>(character->GetCameraSetting(TEXT("AngleStart")) + 1));
		}
	}
	return range;
}

void UCameraSettingBinding::NumberChanged(float const value)
{
	if (!_refreshing)
	{
		if (auto const character = _owner->GetCharacter(); IsValid(character))
		{
			_owner->EditSetting(_setting._id, value);
			_owner->RefreshValues();
		}
	}
}

void UCameraSettingBinding::Refresh()
{
	if (auto const character = _owner->GetCharacter(); IsValid(character))
	{
		_refreshing = true;
		auto const value = character->GetCameraSetting(_setting._id);
		auto const range = ValueRange();
		auto const width = range.Y - range.X;
		// 허용 범위를 먼저 갱신해야 A/B 전환 때 이전 범위에 표시값이 잘리지 않는다.
		_number->SetMinValue(range.X);
		_number->SetMaxValue(range.Y);
		_number->SetMinSliderValue(range.X);
		_number->SetMaxSliderValue(range.Y);
		_slider->SetStepSize(_setting._step / FMath::Max(1.0, width));
		_slider->SetValue(width > 0 ? (value - range.X) / width : 0);
		if (!_number->HasKeyboardFocus())
		{
			_number->SetValue(value);
		}
		if (IsValid(_choice))
		{
			_choice->SetSelectedIndex(FMath::RoundToInt(value));
		}
        auto enabled = true;
        if (_setting._id==TEXT("OrbitSensitivity"))
        {
            enabled=character->GetCameraSetting(TEXT("DragYawLock"))<0.5F;
        }
        if (_setting._id==TEXT("PitchSensitivity"))
        {
            enabled=character->GetCameraSetting(TEXT("DragPitchLock"))<0.5F;
        }
		if (_setting._id == TEXT("Fov"))
		{
			enabled = character->GetCameraSetting(TEXT("Projection"))<0.5F;
		}
		if (_setting._id == TEXT("OrthoWidth"))
		{
			enabled = character->GetCameraSetting(TEXT("Projection"))>0.5F;
		}
		if (_setting._group == TEXT("줌 각도 연출") && _setting._id != TEXT("AutoAngle"))
		{
			enabled = character->GetCameraSetting(TEXT("AutoAngle")) > 0.5F;
		}
		if (_setting._id == TEXT("AngleTarget"))
		{
			enabled &= character->GetCameraSetting(TEXT("AngleMode")) < 0.5F;
		}
		if (_setting._id == TEXT("AngleDelta"))
		{
			enabled &= character->GetCameraSetting(TEXT("AngleMode")) > 0.5F;
		}
		if (_setting._id == TEXT("Framing"))
		{
			enabled = character->GetCameraSetting(TEXT("AutoAngle")) < 0.5F;
		}
        auto const display = FMath::RoundToInt(character->GetCameraSetting(TEXT("OcclusionDisplay")));
        auto const masked = display >= 1 && display <= 3;
        auto const id = _setting._id;
        auto const hidden = id == TEXT("OcclusionFade") || id == TEXT("OcclusionMode") || id == TEXT("OcclusionSilhouette");
        auto const relevant = !hidden
            && (id != TEXT("OcclusionOpacity") || display == 1 || display == 2)
            && (id != TEXT("OcclusionDuration") || masked)
            && (id != TEXT("OcclusionRadius") || display == 2 || display == 3)
            && (id != TEXT("OcclusionSilhouetteStrength") || display == 4);
        if (TObjectPtr<UWidget> const row = _owner->WidgetTree->FindWidget(FName(*(id.ToString() + TEXT("Row")))); IsValid(row))
        {
            row->SetVisibility(relevant ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        }
		if (_setting._id == TEXT("OcclusionAvoidAngle") || _setting._id == TEXT("OcclusionAvoidDelay") || _setting._id == TEXT("OcclusionAvoidSpeed"))
		{
			enabled = character->GetCameraSetting(TEXT("OcclusionAvoid")) > 0.5F && character->GetCameraSetting(TEXT("CollisionEnabled")) > 0.5F;
		}
		if (_setting._id == TEXT("RecoveryPolicy") || _setting._id == TEXT("RecoveryMinimum")
			|| _setting._id == TEXT("RecoveryHighView") || _setting._id == TEXT("OcclusionAvoid")
			|| _setting._group == TEXT("카메라 충돌 · 고급") || _setting._group == TEXT("전환과 복귀 · 고급"))
		{
			enabled = character->GetCameraSetting(TEXT("CollisionEnabled")) > 0.5F;
		}
		if (_setting._group == TEXT("높은 구도 · 고급"))
		{
			enabled = character->GetCameraSetting(TEXT("CollisionEnabled")) > 0.5F && character->GetCameraSetting(TEXT("RecoveryHighView")) > 0.5F;
		}
		if (_setting._id == TEXT("RecoveryFadeTrigger"))
		{
			enabled = character->GetCameraSetting(TEXT("CollisionEnabled")) > 0.5F && character->GetCameraSetting(TEXT("OcclusionFade")) > 0.5F;
		}
		if (IsValid(_toggle))
		{
			_toggle->SetIsChecked(value > 0.5F);
			_toggle->SetIsEnabled(enabled);
		}
		_slider->SetIsEnabled(enabled && width > 0);
		_number->SetIsEnabled(enabled);
		if (IsValid(_choice))
		{
			_choice->SetIsEnabled(enabled);
		}
		auto reason = enabled ? _setting._description : (_setting._id == TEXT("Framing")
			? TEXT("줌 자동 각도 조정 중에는 근접 구도 선행을 사용하지 않습니다.")
			: (character->GetCameraSetting(TEXT("AutoAngle")) <= 0.5F ? TEXT("줌 자동 각도 조정을 켜면 사용할 수 있습니다.")
			: TEXT("선택한 각도 지정 방식에서는 사용하지 않습니다.")));
        if (!enabled && _setting._id==TEXT("OrbitSensitivity"))
        {
            reason=TEXT("좌우 드래그 고정을 끄면 조절할 수 있습니다.");
        }
        if (!enabled && _setting._id==TEXT("PitchSensitivity"))
        {
            reason=TEXT("상하 드래그 고정을 끄면 조절할 수 있습니다.");
        }
		if (!enabled && _setting._id == TEXT("Fov"))
		{
			reason = TEXT("원근 투영에서 사용합니다. 직교 투영에서는 직교 기준 폭을 조절하세요.");
		}
		if (!enabled && _setting._id == TEXT("OrthoWidth"))
		{
			reason = TEXT("직교 투영을 선택하면 사용할 수 있습니다.");
		}
		if (TObjectPtr<UTextBlock> const description = Cast<UTextBlock>(_owner->WidgetTree->FindWidget(FName(*(_setting._id.ToString() + TEXT("Description"))))); IsValid(description))
		{
			description->SetText(FText::FromString(reason));
		}
        if (id == TEXT("OcclusionDisplay"))
        {
            constexpr TCHAR const* descriptions[] = {
                TEXT(""), TEXT("PC를 가린 구조물 전체를 서서히 투명하게 합니다."),
                TEXT("PC 주변만 점무늬로 걷어냅니다."), TEXT("PC 주변만 잘라내 뒤를 보여줍니다."),
                TEXT("가려진 PC 부분을 실루엣으로 표시합니다.")
            };
            auto const hint = CastChecked<UTextBlock>(_owner->WidgetTree->FindWidget(TEXT("OcclusionDisplayHint")));
            hint->SetText(FText::FromString(descriptions[FMath::Clamp(display, 0, 4)]));
            hint->SetVisibility(display == 0 ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
        }
		_slider->SetToolTipText(FText::FromString(reason));
		_number->SetToolTipText(FText::FromString(reason));
		_refreshing = false;
	}
}

void UCameraSettingBinding::ToggleChanged(bool const checked)
{
	if (!_refreshing)
	{
		_owner->EditSetting(_setting._id, checked ? 1.0F : 0.0F);
        _owner->RefreshValues();
	}
}

void UCameraSettingBinding::ChoiceChanged(FString const selected, ESelectInfo::Type const type)
{
	if (type != ESelectInfo::Direct && !_refreshing && IsValid(_choice))
	{
		auto const index = _choice->FindOptionIndex(selected);
		if (index != INDEX_NONE)
		{
			NumberChanged(index);
		}
	}
}

void UCameraSettingsWidget::EditSetting(FName const id, float const value)
{
	if (auto const character = GetCharacter(); IsValid(character))
	{
		// A에서 편집을 시작할 때는 현재 보이는 기본값 전체를 B의 기준으로 삼는다.
		if (_viewingDefaults)
		{
			_candidate = character->GetCameraDefaults();
			_viewingDefaults = false;
		}
		character->SetCameraSetting(id, value);
		_candidate = character->CaptureCameraSettings();
	}
}

void UCameraSettingsWidget::SelectDefault()
{
	if (auto const character = GetCharacter(); IsValid(character) && !_viewingDefaults)
	{
		_candidate = character->CaptureCameraSettings();
		character->ResetCameraSettings();
		_viewingDefaults = true;
		RefreshValues();
	}
}

void UCameraSettingsWidget::SelectCandidate()
{
	if (auto const character = GetCharacter(); IsValid(character) && _viewingDefaults)
	{
		FString error;
		if (character->ApplyCameraSettings(_candidate, error))
		{
			_viewingDefaults = false;
			RefreshValues();
		}
	}
}

void UCameraSettingsWidget::Undo()
{
	if (auto const character = GetCharacter(); IsValid(character) && _hasUndo)
	{
		FString error;
		if (_hasPresetUndo && !FCameraNamedPresets::Save(_presetPath,_undoNamedPresets,error))
		{
			SetFileStatus(error,true);
			return;
		}
		if (character->ApplyCameraSettings(_undoCandidate, error))
		{
			_candidate = _undoCandidate;
			_viewingDefaults = _undoViewDefaults;
			if (_viewingDefaults)
			{
				character->ResetCameraSettings();
			}
			_hasUndo = false;
			if (_hasPresetUndo)
			{
				_namedPresets = _undoNamedPresets;
				_selectedPreset = _undoSelectedPreset;
				_hasPresetUndo = false;
			}
			RefreshValues();
			SetFileStatus(TEXT("직전 조정값·비교 상태와 프리셋 목록을 복구했습니다."));
		}
	}
}


UCameraChoiceBox::UCameraChoiceBox()
{
	InitFont(CameraFont(15));
	InitForegroundColor(FLinearColor(0.91F, 0.88F, 0.8F));
	auto style = GetWidgetStyle();
	auto comboButton = style.ComboButtonStyle;
	auto button = comboButton.ButtonStyle;
	FSlateBrush brush;
	brush.DrawAs = ESlateBrushDrawType::Box;
	brush.TintColor = FLinearColor(0.035F, 0.07F, 0.12F);
	button.SetNormal(brush).SetHovered(brush).SetPressed(brush);
	comboButton.SetButtonStyle(button);
	comboButton.SetMenuBorderBrush(brush);
	style.SetComboButtonStyle(comboButton);
	SetWidgetStyle(style);
	// 펼친 목록은 버튼과 별도의 행 글자색을 사용한다.
	auto row = GetItemStyle();
	row.SetTextColor(FLinearColor(.93F, .90F, .82F));
	row.SetSelectedTextColor(FLinearColor(.015F, .025F, .045F));
	row.SetEvenRowBackgroundBrush(brush).SetOddRowBackgroundBrush(brush);
	auto hover = brush;
	hover.TintColor = FLinearColor(.08F, .15F, .24F);
	row.SetEvenRowBackgroundHoveredBrush(hover).SetOddRowBackgroundHoveredBrush(hover);
	auto selected = brush;
	selected.TintColor = FLinearColor(.85F, .65F, .25F);
	row.SetActiveBrush(selected).SetInactiveBrush(selected);
	row.SetActiveHoveredBrush(selected).SetInactiveHoveredBrush(selected);
	SetItemStyle(row);
}

void UCameraChoiceBox::SetListOpen(bool const open)
{
	if (MyComboBox.IsValid())
	{
		MyComboBox->SetIsOpen(open);
	}
}
