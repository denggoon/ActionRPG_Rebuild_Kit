#include "TimeOfDaySettingsWidget.h"
#include "WadingSettingsBinding.h"
#include "WadingMovementComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/CheckBox.h"
#include "Components/SpinBox.h"
#include "Components/ExpandableArea.h"
#include "Engine/Font.h"
#include "GameFramework/Pawn.h"

void UWadingSettingsBinding::EnabledChanged(bool const enabled)
{
    _movement->SetTuning(enabled,_movement->GetWaistSpeed(),_movement->GetTransition());
}
void UWadingSettingsBinding::WaistChanged(float const value)
{
    _movement->SetTuning(_movement->IsEnabled(),value/100,_movement->GetTransition());
}
void UWadingSettingsBinding::TransitionChanged(float const value)
{
    _movement->SetTuning(_movement->IsEnabled(),_movement->GetWaistSpeed(),value);
}
void UTimeOfDaySettingsWidget::AddWadingSettings(UVerticalBox& parent)
{
    TObjectPtr<APawn> const pawn = GetOwningPlayerPawn();
    TObjectPtr<UWadingMovementComponent> const movement = IsValid(pawn) ? pawn->FindComponentByClass<UWadingMovementComponent>() : nullptr;
    if (!IsValid(movement))
    {
        return;
    }
    _wadingBinding = NewObject<UWadingSettingsBinding>(this);
    _wadingBinding->_movement = movement;
    auto const text = [this](FString const& value,int32 const size)
    {
        TObjectPtr<UTextBlock> const block = WidgetTree->ConstructWidget<UTextBlock>();
        block->SetText(FText::FromString(value));
        block->SetFont(FSlateFontInfo(LoadObject<UFont>(nullptr,TEXT("/Game/UI/Fonts/F_NanumGothic.F_NanumGothic")),size));
        block->SetColorAndOpacity(FSlateColor(FLinearColor(.85F,.88F,.9F)));
        block->SetAutoWrapText(true);
        return block;
    };
    TObjectPtr<UExpandableArea> const group = WidgetTree->ConstructWidget<UExpandableArea>(UExpandableArea::StaticClass(),TEXT("WadingGroup"));
    group->SetContentForSlot(TEXT("Header"),text(TEXT("수중 이동 · 플레이 테스트"),16));
    TObjectPtr<UVerticalBox> const body = WidgetTree->ConstructWidget<UVerticalBox>();
    group->SetContentForSlot(TEXT("Body"),body);
    group->SetHeaderPadding(FMargin(6));
    group->SetBorderColor(FSlateColor(FLinearColor(.025F,.045F,.07F)));
    parent.AddChildToVerticalBox(group)->SetPadding(FMargin(0,12));
    body->AddChildToVerticalBox(text(TEXT("이동 규칙입니다. 환경 A/B·초기화·내보내기와 별도로 저장됩니다."),12));
    TObjectPtr<UCheckBox> const enabled = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass(),TEXT("WadingEnabled"));
    enabled->SetContent(text(TEXT("수중 이동 감속 사용"),14));
    enabled->SetIsChecked(movement->IsEnabled());
    enabled->OnCheckStateChanged.AddDynamic(_wadingBinding,&UWadingSettingsBinding::EnabledChanged);
    body->AddChildToVerticalBox(enabled)->SetPadding(FMargin(0,10));
    body->AddChildToVerticalBox(text(TEXT("물튀김 효과를 꺼도 깊이에 따른 이동 감속은 유지합니다."),12));
    body->AddChildToVerticalBox(text(TEXT("허리 깊이 이동속도 (%)"),14))->SetPadding(FMargin(0,10,0,2));
    body->AddChildToVerticalBox(text(TEXT("육지 속도 대비 비율입니다. 얕은 물은 더 약하게 감속합니다."),12));
    TObjectPtr<USpinBox> const waist = WidgetTree->ConstructWidget<USpinBox>(USpinBox::StaticClass(),TEXT("WadingWaistSpeed"));
    waist->SetMinValue(30); waist->SetMaxValue(100); waist->SetDelta(1); waist->SetValue(movement->GetWaistSpeed()*100);
    waist->SetFont(FSlateFontInfo(LoadObject<UFont>(nullptr,TEXT("/Game/UI/Fonts/F_NanumGothic.F_NanumGothic")),15));
    waist->SetForegroundColor(FLinearColor(.95F,.88F,.68F));
    waist->SetMaxFractionalDigits(0);
    waist->OnValueChanged.AddDynamic(_wadingBinding,&UWadingSettingsBinding::WaistChanged);
    auto const styleNumber = [](USpinBox& number)
    {
        number.SetMinDesiredWidth(100);
        auto style = number.GetWidgetStyle();
        FSlateBrush brush;
        brush.DrawAs = ESlateBrushDrawType::Box;
        brush.TintColor = FLinearColor(.015F,.035F,.065F);
        style.SetBackgroundBrush(brush).SetActiveBackgroundBrush(brush).SetHoveredBackgroundBrush(brush);
        style.SetActiveFillBrush(brush).SetInactiveFillBrush(brush).SetHoveredFillBrush(brush);
        number.SetWidgetStyle(style);
    };
    styleNumber(*waist);
    body->AddChildToVerticalBox(waist)->SetHorizontalAlignment(HAlign_Left);
    body->AddChildToVerticalBox(text(TEXT("감속 전환시간 (초)"),14))->SetPadding(FMargin(0,10,0,2));
    body->AddChildToVerticalBox(text(TEXT("값이 클수록 입수·출수 때 속도 변화가 완만해집니다."),12));
    TObjectPtr<USpinBox> const transition = WidgetTree->ConstructWidget<USpinBox>(USpinBox::StaticClass(),TEXT("WadingTransition"));
    transition->SetMinValue(.1F); transition->SetMaxValue(1); transition->SetDelta(.05F); transition->SetValue(movement->GetTransition());
    transition->SetFont(waist->GetFont());
    transition->SetForegroundColor(FLinearColor(.95F,.88F,.68F));
    transition->SetMaxFractionalDigits(2);
    transition->OnValueChanged.AddDynamic(_wadingBinding,&UWadingSettingsBinding::TransitionChanged);
    styleNumber(*transition);
    body->AddChildToVerticalBox(transition)->SetHorizontalAlignment(HAlign_Left);
}
