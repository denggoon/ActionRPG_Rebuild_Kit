#include "TestLevelHUDWidget.h"
#include "RegionMapWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "GameFramework/PlayerController.h"
#include "Framework/Application/SlateApplication.h"
#include "GameplayInputPolicy.h"

void UTestLevelHUDWidget::InitializeMaps()
{
    if (!IsValid(GetOwningPlayer()) || IsValid(_worldMap))
    {
        return;
    }
    _worldMap=CreateWidget<URegionMapWidget>(GetOwningPlayer());
    _worldMap->_toggleRequested.BindUObject(this,&UTestLevelHUDWidget::ToggleWorldMap);
    TObjectPtr<UCanvasPanelSlot> const worldSlot=_root->AddChildToCanvas(_worldMap);
    worldSlot->SetAnchors(FAnchors(0,0,1,1));
    worldSlot->SetOffsets(FMargin(8));
    worldSlot->SetZOrder(450);
    _worldMap->SetVisibility(ESlateVisibility::Collapsed);
    _minimap=CreateWidget<URegionMapWidget>(GetOwningPlayer());
    _minimap->SetMinimap(true);
    _minimap->_toggleRequested.BindUObject(this,&UTestLevelHUDWidget::ToggleWorldMap);
    TObjectPtr<UCanvasPanel> const mask=_paths.FindRef(TEXT("Minimap"));
    if (IsValid(mask))
    {
        mask->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        for (auto const& key : {TEXT("Minimap/MapMask"),TEXT("Minimap/MapMask/ForestPreview"),TEXT("Minimap/MapMask/LakePreview"),TEXT("Minimap/MapMask/PlayerPointer"),TEXT("Minimap/MapMask/North"),TEXT("Minimap/Frame"),TEXT("Minimap/MapHint")})
        {
            if (IsValid(_paths.FindRef(key)))
            {
                _paths[key]->SetVisibility(ESlateVisibility::Collapsed);
            }
        }
        TObjectPtr<UCanvasPanelSlot> const miniSlot=mask->AddChildToCanvas(_minimap);
        miniSlot->SetAnchors(FAnchors(0,0,1,1));
        miniSlot->SetOffsets(FMargin(0));
        miniSlot->SetZOrder(30);
    }
}
bool UTestLevelHUDWidget::IsWorldMapOpen() const
{
    return IsValid(_worldMap) && _worldMap->IsVisible();
}
void UTestLevelHUDWidget::ToggleWorldMap()
{
    if (!IsValid(_worldMap) || IsScreenshotModeActive() || GameplayInput::IsBlocked(*GetOwningPlayer()) || IsInputHelpOpen() || _paused)
    {
        return;
    }
    auto const opening=!IsWorldMapOpen();
    _worldMap->SetVisibility(opening ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    if (opening)
    {
        _worldMap->FitMap();
    }
    ResetJoystick();
    GetOwningPlayer()->FlushPressedKeys();
    if (FSlateApplication::IsInitialized())
    {
        FSlateApplication::Get().SetAllUserFocusToGameViewport(EFocusCause::SetDirectly);
    }
}
bool UTestLevelHUDWidget::HandleMapKey(FKey const key,bool const pressed,bool const repeat)
{
    if (!IsWorldMapOpen())
    {
        return false;
    }
    if ((key==EKeys::M || key==EKeys::Escape) && pressed && !repeat)
    {
        ToggleWorldMap();
    }
    return true;
}
