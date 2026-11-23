#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RegionMapWidget.generated.h"
class ULocalMapSubsystem;
class UMaterialInstanceDynamic;
class UFont;
class UTexture2D;

UCLASS()
class ACTIONRPG_API URegionMapWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    FSimpleDelegate _toggleRequested;
    void SetMinimap(bool const value)
    {
        _minimap=value;
        SetToolTipText(value ? FText::FromString(TEXT("지도 클릭: 월드맵 열기 · 나침반 클릭: 미니맵 방향 전환")) : FText::GetEmpty());
    }
    void FitMap();
    void CenterOnPlayer();
    void ChangeZoom(float const factor);
    float GetZoom() const { return _zoom; }
    FVector2D GetMapOrigin() const;
    float GetMapSize() const;
    FVector2D RotateMapOffset(FVector2D const& offset) const;
    FVector2D GetPlayerMapDirection() const;
    FVector2D GetOrientationButtonCenter() const;
    FBox2D GetOrientationOptionsBounds() const;
    FVector2D GetViewCenter() const { return _center; }
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(FGeometry const& geometry,float const deltaSeconds) override;
    virtual int32 NativePaint(FPaintArgs const& args,FGeometry const& geometry,FSlateRect const& cullingRect,FSlateWindowElementList& elements,int32 layer,FWidgetStyle const& style,bool const enabled) const override;
    virtual FReply NativeOnMouseButtonDown(FGeometry const& geometry,FPointerEvent const& event) override;
    virtual FReply NativeOnMouseMove(FGeometry const& geometry,FPointerEvent const& event) override;
    virtual FReply NativeOnMouseButtonUp(FGeometry const& geometry,FPointerEvent const& event) override;
    virtual FReply NativeOnMouseWheel(FGeometry const& geometry,FPointerEvent const& event) override;
    virtual void NativeOnMouseCaptureLost(FCaptureLostEvent const& event) override;
    virtual FReply NativeOnTouchStarted(FGeometry const& geometry,FPointerEvent const& event) override;
    virtual FReply NativeOnTouchMoved(FGeometry const& geometry,FPointerEvent const& event) override;
    virtual FReply NativeOnTouchEnded(FGeometry const& geometry,FPointerEvent const& event) override;
private:
    UPROPERTY() TObjectPtr<ULocalMapSubsystem> _model;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> _material;
    UPROPERTY() TObjectPtr<UFont> _font;
    UPROPERTY() TObjectPtr<UTexture2D> _compassTexture;
    FVector2D _center{.5,.5};
    FVector2D _pointerStart;
    FVector2D _lastPointer;
    float _heading=0;
    float _zoom=1;
    float _miniWidth=8000;
    bool _minimap=false;
    bool _dragging=false;
    bool _moved=false;
    bool _showNPC=true;
    bool _showTraining=true;
    FReply Press(FGeometry const& geometry,FPointerEvent const& event);
    FReply Move(FGeometry const& geometry,FPointerEvent const& event);
    FReply Release(FGeometry const& geometry,FPointerEvent const& event);
};
