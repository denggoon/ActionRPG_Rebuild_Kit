#include "CameraSettingsWidget.h"
#include "CameraSettingsPreset.h"
#include "TestLevelCharacter.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Font.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"

namespace
{
    FSlateFontInfo PresetFont(int32 const size)
    {
        TObjectPtr<UFont> const font = LoadObject<UFont>(nullptr,TEXT("/Game/UI/Fonts/F_NanumGothic.F_NanumGothic"));
        return FSlateFontInfo(font,size);
    }
    TObjectPtr<UTextBlock> PresetText(UWidgetTree& tree, FString const& text, int32 const size)
    {
        TObjectPtr<UTextBlock> const label = tree.ConstructWidget<UTextBlock>();
        label->SetFont(PresetFont(size));
        label->SetText(FText::FromString(text));
        label->SetColorAndOpacity(FLinearColor(.93F,.90F,.82F));
        label->SetAutoWrapText(true);
        return label;
    }
    TObjectPtr<UButton> PresetButton(UWidgetTree& tree, FName const name, FString const& text)
    {
        TObjectPtr<UButton> const button = tree.ConstructWidget<UButton>(UButton::StaticClass(),name);
        auto style = button->GetStyle();
        FSlateBrush brush;
        brush.DrawAs = ESlateBrushDrawType::Box;
        brush.TintColor = FLinearColor(.035F,.07F,.12F);
        style.SetNormal(brush).SetHovered(brush).SetPressed(brush).SetNormalPadding(FMargin(6,8)).SetPressedPadding(FMargin(6,8));
        button->SetStyle(style);
        TObjectPtr<UTextBlock> const label = PresetText(tree,text,13);
        label->SetJustification(ETextJustify::Center);
        label->SetAutoWrapText(false);
        button->SetContent(label);
        TObjectPtr<UButtonSlot> const slot = CastChecked<UButtonSlot>(label->Slot);
        slot->SetHorizontalAlignment(HAlign_Center);
        slot->SetVerticalAlignment(VAlign_Center);
        return button;
    }
}

void UCameraSettingsWidget::BuildPresetControls()
{
    TObjectPtr<UVerticalBox> const body = CastChecked<UVerticalBox>(WidgetTree->FindWidget(TEXT("SettingsBody")));
    TObjectPtr<UVerticalBox> const section = WidgetTree->ConstructWidget<UVerticalBox>();
    CastChecked<UVerticalBoxSlot>(body->InsertChildAt(5,section))->SetPadding(FMargin(0,6,0,8));
    section->AddChildToVerticalBox(PresetText(*WidgetTree,TEXT("카메라 프리셋 · 선택 후 모든 수치 조정 가능"),12));
    _presetChoice = WidgetTree->ConstructWidget<UCameraChoiceBox>(UCameraChoiceBox::StaticClass(),TEXT("CameraPresetChoice"));
    _presetChoice->SetContentPadding(FMargin(10,6));
    section->AddChildToVerticalBox(_presetChoice)->SetPadding(FMargin(0,5));
    TObjectPtr<UHorizontalBox> const actions = WidgetTree->ConstructWidget<UHorizontalBox>();
    section->AddChildToVerticalBox(actions);
    for (auto const& pair : TArray<TPair<FName,FString>>{{TEXT("SaveCameraPreset"),TEXT("새로 저장")},{TEXT("OverwriteCameraPreset"),TEXT("덮어쓰기")},{TEXT("RenameCameraPreset"),TEXT("이름 변경")},{TEXT("DeleteCameraPreset"),TEXT("삭제")}})
    {
        auto const button = PresetButton(*WidgetTree,pair.Key,pair.Value);
        auto const slot = actions->AddChildToHorizontalBox(button);
        slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        slot->SetPadding(FMargin(0,0,pair.Key==TEXT("DeleteCameraPreset") ? 0 : 5,0));
    }
    TObjectPtr<UTextBlock> const state = PresetText(*WidgetTree,TEXT(""),11);
    state->Rename(TEXT("CameraPresetState"));
    section->AddChildToVerticalBox(state)->SetPadding(FMargin(0,4,0,0));
    TObjectPtr<UCanvasPanel> const root = CastChecked<UCanvasPanel>(WidgetTree->RootWidget);
    _presetPopup = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("CameraPresetPopup"));
    _presetPopup->SetBrushColor(FLinearColor(.01F,.018F,.03F,.99F));
    _presetPopup->SetHorizontalAlignment(HAlign_Center);
    _presetPopup->SetVerticalAlignment(VAlign_Center);
    auto const popupSlot = root->AddChildToCanvas(_presetPopup);
    popupSlot->SetAnchors(FAnchors(0,0,0,1));
    popupSlot->SetOffsets(FMargin(0,0,_panelWidth,0));
    popupSlot->SetZOrder(20);
    TObjectPtr<USizeBox> const size = WidgetTree->ConstructWidget<USizeBox>();
    size->SetWidthOverride(_panelWidth-48);
    _presetPopup->SetContent(size);
    TObjectPtr<UVerticalBox> const popupBody = WidgetTree->ConstructWidget<UVerticalBox>();
    size->SetContent(popupBody);
    _presetPopupTitle = PresetText(*WidgetTree,TEXT(""),20);
    popupBody->AddChildToVerticalBox(_presetPopupTitle)->SetPadding(FMargin(0,0,0,16));
    _presetName = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(),TEXT("CameraPresetName"));
    auto nameStyle = _presetName->GetWidgetStyle();
    nameStyle.SetFont(PresetFont(16));
    nameStyle.SetForegroundColor(FLinearColor(.93F,.90F,.82F));
    FSlateBrush background;
    background.DrawAs = ESlateBrushDrawType::Box;
    background.TintColor = FLinearColor(.04F,.07F,.11F);
    nameStyle.BackgroundImageNormal = background;
    nameStyle.BackgroundImageHovered = background;
    nameStyle.BackgroundImageFocused = background;
    nameStyle.BackgroundImageReadOnly = background;
    _presetName->SetWidgetStyle(nameStyle);
    _presetName->SetHintText(FText::FromString(TEXT("프리셋 이름 · 최대 40자")));
    popupBody->AddChildToVerticalBox(_presetName);
    _presetPopupError = PresetText(*WidgetTree,TEXT(""),13);
    popupBody->AddChildToVerticalBox(_presetPopupError)->SetPadding(FMargin(0,12));
    TObjectPtr<UHorizontalBox> const popupActions = WidgetTree->ConstructWidget<UHorizontalBox>();
    popupBody->AddChildToVerticalBox(popupActions);
    for (auto const& pair : TArray<TPair<FName,FString>>{{TEXT("CameraPresetAccept"),TEXT("확인")},{TEXT("CameraPresetCancel"),TEXT("취소")}})
    {
        popupActions->AddChildToHorizontalBox(PresetButton(*WidgetTree,pair.Key,pair.Value))->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    }
    _presetPopup->SetVisibility(ESlateVisibility::Collapsed);
}

void UCameraSettingsWidget::InitializeNamedPresets()
{
    auto const character = GetCharacter();
    if (!IsValid(character) || character->GetCameraDefaults().IsEmpty())
    {
        return;
    }
    _namedPresets = FCameraNamedPresets::BuiltIns(character->GetCameraDefaults(),character->GetLegacyCameraDefaults());
    _presetPath = FPaths::ProjectSavedDir()/TEXT("CameraPresets/UserPresets.json");
    // 검사는 사용자 목록을 읽거나 덮어쓰지 않는다.
    auto const verifying = FParse::Param(FCommandLine::Get(),TEXT("VerifyCameraSettings")) || FParse::Param(FCommandLine::Get(),TEXT("VerifyCameraLibrary")) || FParse::Param(FCommandLine::Get(),TEXT("VerifyCameraDragLocks")) || FParse::Param(FCommandLine::Get(),TEXT("VerifyPresetStatus")) || FParse::Param(FCommandLine::Get(),TEXT("VerifyPresetCycle"));
    if (verifying)
    {
        _presetPath = FPaths::ProjectSavedDir()/TEXT("CameraPresetVerification/UserPresets.json");
    }
    FString error;
    if (!verifying && IFileManager::Get().FileExists(*_presetPath) && !FCameraNamedPresets::Load(_presetPath,_namedPresets,error))
    {
        SetFileStatus(error,true);
    }
    _candidate = character->CaptureCameraSettings();
    _namedPresets[0]._draft = _candidate;
    _namedPresetsReady = true;
    _presetChoice = CastChecked<UCameraChoiceBox>(WidgetTree->FindWidget(TEXT("CameraPresetChoice")));
    _presetPopup = CastChecked<UBorder>(WidgetTree->FindWidget(TEXT("CameraPresetPopup")));
    _presetName = CastChecked<UEditableTextBox>(WidgetTree->FindWidget(TEXT("CameraPresetName")));
    TObjectPtr<UVerticalBox> const popupBody = CastChecked<UVerticalBox>(_presetName->GetParent());
    _presetPopupTitle = CastChecked<UTextBlock>(popupBody->GetChildAt(0));
    _presetPopupError = CastChecked<UTextBlock>(popupBody->GetChildAt(2));
    _presetChoice->OnSelectionChanged.AddDynamic(this,&UCameraSettingsWidget::PresetChanged);
    CastChecked<UButton>(WidgetTree->FindWidget(TEXT("SaveCameraPreset")))->OnClicked.AddDynamic(this,&UCameraSettingsWidget::SaveNamedPreset);
    CastChecked<UButton>(WidgetTree->FindWidget(TEXT("OverwriteCameraPreset")))->OnClicked.AddDynamic(this,&UCameraSettingsWidget::OverwriteNamedPreset);
    CastChecked<UButton>(WidgetTree->FindWidget(TEXT("RenameCameraPreset")))->OnClicked.AddDynamic(this,&UCameraSettingsWidget::RenameNamedPreset);
    CastChecked<UButton>(WidgetTree->FindWidget(TEXT("DeleteCameraPreset")))->OnClicked.AddDynamic(this,&UCameraSettingsWidget::DeleteNamedPreset);
    CastChecked<UButton>(WidgetTree->FindWidget(TEXT("CameraPresetAccept")))->OnClicked.AddDynamic(this,&UCameraSettingsWidget::AcceptPresetPopup);
    CastChecked<UButton>(WidgetTree->FindWidget(TEXT("CameraPresetCancel")))->OnClicked.AddDynamic(this,&UCameraSettingsWidget::CancelPresetPopup);
    _presetName->OnTextCommitted.AddDynamic(this,&UCameraSettingsWidget::PresetNameCommitted);
}

void UCameraSettingsWidget::RememberPresetDraft()
{
    if (_namedPresetsReady && _namedPresets.IsValidIndex(_selectedPreset))
    {
        if (auto const character = GetCharacter(); IsValid(character))
        {
            _namedPresets[_selectedPreset]._draft = _viewingDefaults ? _candidate : character->CaptureCameraSettings();
        }
    }
}

void UCameraSettingsWidget::RememberPresetUndo()
{
    RememberPresetDraft();
    _undoNamedPresets = _namedPresets;
    _undoSelectedPreset = _selectedPreset;
    _hasPresetUndo = _namedPresetsReady;
}

bool UCameraSettingsWidget::SelectNamedPreset(int32 const index, FString& error)
{
    auto const character = GetCharacter();
    if (!_namedPresets.IsValidIndex(index) || !IsValid(character))
    {
        error = TEXT("선택할 카메라 프리셋이 없습니다.");
        return false;
    }
    RememberPresetDraft();
    if (!character->ApplyCameraSettings(_namedPresets[index]._draft,error))
    {
        return false;
    }
    _selectedPreset = index;
    _candidate = _namedPresets[index]._draft;
    _viewingDefaults = false;
    RefreshValues();
    SetFileStatus(TEXT("B에 선택한 프리셋의 작업값을 적용했습니다. 다른 프리셋의 작업값은 보관됩니다."));
    return true;
}

bool UCameraSettingsWidget::SelectNextPreset(FString& error)
{
    if (!_namedPresetsReady || _namedPresets.IsEmpty())
    {
        error=TEXT("카메라 프리셋이 준비되지 않았습니다.");
        return false;
    }
    auto const current=_viewingDefaults ? 0 : _selectedPreset;
    return SelectNamedPreset((current+1)%_namedPresets.Num(),error);
}

void UCameraSettingsWidget::RefreshPresetControls()
{
    if (!_namedPresetsReady)
    {
        return;
    }
    _refreshingPresets = true;
    bool rebuild = _presetChoice->GetOptionCount()!=_namedPresets.Num();
    for (int32 index=0;!rebuild && index<_namedPresets.Num();++index)
    {
        rebuild = _presetChoice->GetOptionAtIndex(index)!=_namedPresets[index]._name;
    }
    if (rebuild)
    {
        _presetChoice->ClearOptions();
        for (auto const& preset : _namedPresets)
        {
            _presetChoice->AddOption(preset._name);
        }
    }
    _presetChoice->SetSelectedIndex(_selectedPreset);
    auto const user = !_namedPresets[_selectedPreset]._builtIn;
    for (auto const name : {TEXT("OverwriteCameraPreset"),TEXT("RenameCameraPreset"),TEXT("DeleteCameraPreset")})
    {
        WidgetTree->FindWidget(FName(name))->SetIsEnabled(user);
    }
    auto const character = GetCharacter();
    auto const modified = IsValid(character) && !character->CaptureCameraSettings().OrderIndependentCompareEqual(_namedPresets[_selectedPreset]._values);
    CastChecked<UTextBlock>(WidgetTree->FindWidget(TEXT("CameraPresetState")))->SetText(FText::FromString(_viewingDefaults ? TEXT("A 패키지 기본값 비교 중 · B 작업값은 유지됩니다.") : modified ? TEXT("변경된 작업값 · 새로 저장하거나 덮어써서 보관하세요.") : TEXT("저장된 프리셋 값과 같습니다.")));
    _refreshingPresets = false;
}

FString UCameraSettingsWidget::GetPresetStatusLabel() const
{
    auto const character = GetCharacter();
    if (!_namedPresetsReady || !IsValid(character))
    {
        return TEXT("기본 카메라");
    }
    auto const index = _viewingDefaults ? 0 : _selectedPreset;
    if (!_namedPresets.IsValidIndex(index))
    {
        return TEXT("사용자 조정");
    }
    auto const& preset = _namedPresets[index];
    auto name = preset._name;
    // 기본 제공 이름의 참고 게임명만 줄이고 사용자 이름은 그대로 표시한다.
    if (preset._builtIn)
    {
        int32 suffix = INDEX_NONE;
        if (name.EndsWith(TEXT("참고)")) && name.FindChar(TEXT('('),suffix))
        {
            name = name.Left(suffix).TrimEnd();
        }
    }
    auto const values = character->CaptureCameraSettings();
    auto modified = values.Num()!=preset._values.Num();
    for (auto const& value : preset._values)
    {
        modified |= !values.Contains(value.Key) || !FMath::IsNearlyEqual(values.FindRef(value.Key),value.Value,.001F);
    }
    return name + (modified ? TEXT(" · 조정됨") : TEXT(""));
}

bool UCameraSettingsWidget::CommitNamedPreset(FName const action, FString const& name, FString& error)
{
    auto const character = GetCharacter();
    if (!IsValid(character) || !_namedPresets.IsValidIndex(_selectedPreset))
    {
        error = TEXT("카메라가 준비되지 않았습니다.");
        return false;
    }
    auto next = _namedPresets;
    auto selected = _selectedPreset;
    auto const values = character->CaptureCameraSettings();
    if (action==TEXT("Save"))
    {
        if (next.FilterByPredicate([](FCameraNamedPreset const& preset){return !preset._builtIn;}).Num()>=32)
        {
            error = TEXT("사용자 프리셋은 최대 32개입니다.");
            return false;
        }
        if (!FCameraNamedPresets::ValidateName(name,next,INDEX_NONE,error))
        {
            return false;
        }
        next.Add({name,values,values,false});
        selected = next.Num()-1;
    }
    else
    {
        if (next[selected]._builtIn)
        {
            error = TEXT("기본 제공 프리셋은 새로 저장하여 사용해 주세요.");
            return false;
        }
        if (action==TEXT("Rename"))
        {
            if (!FCameraNamedPresets::ValidateName(name,next,selected,error))
            {
                return false;
            }
            next[selected]._name = name;
            next[selected]._draft = _viewingDefaults ? _candidate : values;
        }
        else if (action==TEXT("Overwrite"))
        {
            next[selected]._values = values;
            next[selected]._draft = values;
        }
        else if (action==TEXT("Delete"))
        {
            next.RemoveAt(selected);
            selected = 0;
            next[0]._draft = values;
        }
        else
        {
            error = TEXT("지원하지 않는 프리셋 작업입니다.");
            return false;
        }
    }
    if (!FCameraNamedPresets::Save(_presetPath,next,error))
    {
        return false;
    }
    RememberPresetUndo();
    _undoCandidate = _viewingDefaults ? _candidate : values;
    _undoViewDefaults = _viewingDefaults;
    _hasUndo = true;
    // 현재 프리셋의 미확정 수치도 다른 항목 선택 후 돌아올 수 있게 보관한다.
    if (action==TEXT("Save"))
    {
        next[_selectedPreset]._draft = _viewingDefaults ? _candidate : values;
    }
    _namedPresets = MoveTemp(next);
    _selectedPreset = selected;
    if (action!=TEXT("Rename"))
    {
        _candidate = values;
        _viewingDefaults = false;
    }
    RefreshValues();
    return true;
}

void UCameraSettingsWidget::PresetChanged(FString const selected, ESelectInfo::Type const type)
{
    if (!_refreshingPresets && type!=ESelectInfo::Direct)
    {
        FString error;
        if (!SelectNamedPreset(_presetChoice->FindOptionIndex(selected),error))
        {
            SetFileStatus(error,true);
        }
    }
}

void UCameraSettingsWidget::OpenPresetPopup(FName const action)
{
    if (!_namedPresetsReady)
    {
        return;
    }
    _presetAction = action;
    _presetPopupTitle->SetText(FText::FromString(action==TEXT("Save") ? TEXT("새 카메라 프리셋 저장") : action==TEXT("Rename") ? TEXT("프리셋 이름 변경") : action==TEXT("Delete") ? TEXT("사용자 프리셋 삭제") : TEXT("현재 화면의 수치로 덮어쓰기")));
    _presetName->SetText(FText::FromString(action==TEXT("Save") ? TEXT("") : _namedPresets[_selectedPreset]._name));
    _presetName->SetIsReadOnly(action==TEXT("Delete") || action==TEXT("Overwrite"));
    _presetPopupError->SetText(FText::FromString(action==TEXT("Delete") ? TEXT("삭제해도 현재 구도는 유지됩니다. 되돌리기로 복구할 수 있습니다.") : _viewingDefaults ? TEXT("현재 보이는 A 패키지 기본값을 저장합니다.") : TEXT("현재 보이는 B의 전체 카메라 수치를 저장합니다.")));
    _presetPopup->SetVisibility(ESlateVisibility::Visible);
    if (action==TEXT("Save") || action==TEXT("Rename"))
    {
        _presetName->SetKeyboardFocus();
    }
}

void UCameraSettingsWidget::ClosePresetPopup()
{
    _presetPopup->SetVisibility(ESlateVisibility::Collapsed);
    FSlateApplication::Get().ClearKeyboardFocus(EFocusCause::Cleared);
}
void UCameraSettingsWidget::SaveNamedPreset() { OpenPresetPopup(TEXT("Save")); }
void UCameraSettingsWidget::OverwriteNamedPreset() { OpenPresetPopup(TEXT("Overwrite")); }
void UCameraSettingsWidget::RenameNamedPreset() { OpenPresetPopup(TEXT("Rename")); }
void UCameraSettingsWidget::DeleteNamedPreset() { OpenPresetPopup(TEXT("Delete")); }
void UCameraSettingsWidget::CancelPresetPopup() { ClosePresetPopup(); }
void UCameraSettingsWidget::AcceptPresetPopup()
{
    FString error;
    if (!CommitNamedPreset(_presetAction,_presetName->GetText().ToString().TrimStartAndEnd(),error))
    {
        _presetPopupError->SetText(FText::FromString(error));
        return;
    }
    ClosePresetPopup();
    SetFileStatus(TEXT("프리셋 목록을 저장했습니다. 패키지 기본값은 유지됩니다."));
}
void UCameraSettingsWidget::PresetNameCommitted(FText const& text, ETextCommit::Type const type)
{
    if (type==ETextCommit::OnEnter && _presetPopup->GetVisibility()==ESlateVisibility::Visible)
    {
        AcceptPresetPopup();
    }
}
