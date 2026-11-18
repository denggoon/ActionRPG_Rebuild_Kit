#include "RegionMapWidget.h"
#include "LocalMapSubsystem.h"
#include "LocalMapData.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Rendering/DrawElements.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Styling/CoreStyle.h"
#include "Brushes/SlateRoundedBoxBrush.h"

void URegionMapWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    SetIsFocusable(false);
    // NativePaint로 그린 지도도 실제 포인터 입력 경로에 등록한다.
    SetVisibility(ESlateVisibility::Visible);
    _compassTexture=LoadObject<UTexture2D>(nullptr,TEXT("/Game/UI/Maps/T_MinimapCompass.T_MinimapCompass"));
    _font=LoadObject<UFont>(nullptr,TEXT("/Game/UI/Fonts/F_NanumGothic.F_NanumGothic"));
    if (IsValid(GetOwningLocalPlayer()))
    {
        _model=GetOwningLocalPlayer()->GetSubsystem<ULocalMapSubsystem>();
        _model->Refresh();
    }
}
void URegionMapWidget::NativeTick(FGeometry const& geometry,float const deltaSeconds)
{
    Super::NativeTick(geometry,deltaSeconds);
    if (!IsValid(_model))
    {
        return;
    }
    _model->Refresh();
    auto const data=_model->GetData();
    if (_minimap && IsValid(data))
    {
        CenterOnPlayer();
        TObjectPtr<APlayerCameraManager> const camera=IsValid(GetOwningPlayer()) ? GetOwningPlayer()->PlayerCameraManager : nullptr;
        // 화면과 지도를 같은 방위로 맞춰 좌우 이동이 화살표에서도 같은 방향으로 보이게 한다.
        _heading=_model->IsHeadingUp() && IsValid(camera) ? FMath::DegreesToRadians(camera->GetCameraRotation().Yaw) : 0;
        if (!IsValid(_material) && IsValid(data->_minimapMaterial))
        {
            _material=UMaterialInstanceDynamic::Create(data->_minimapMaterial,this);
            _material->SetTextureParameterValue(TEXT("Map"),data->_texture);
        }
        if (IsValid(_material))
        {
            _material->SetVectorParameterValue(TEXT("Center"),FLinearColor(_center.X,_center.Y,0,0));
            _material->SetScalarParameterValue(TEXT("Span"),_miniWidth/data->_worldSize);
            _material->SetVectorParameterValue(TEXT("Rotation"),FLinearColor(FMath::Cos(_heading),FMath::Sin(_heading),0,0));
        }
    }
}
FVector2D URegionMapWidget::RotateMapOffset(FVector2D const& offset) const
{
    auto const angle=_minimap ? _heading : 0;
    auto const c=FMath::Cos(angle);
    auto const s=FMath::Sin(angle);
    return {c*offset.X+s*offset.Y,-s*offset.X+c*offset.Y};
}
FVector2D URegionMapWidget::GetPlayerMapDirection() const
{
    TObjectPtr<APawn> const pawn=GetOwningPlayerPawn();
    if (!IsValid(pawn))
    {
        return {0,-1};
    }
    auto direction=pawn->GetActorForwardVector();
    auto const velocity=pawn->GetVelocity();
    // 가드 옆걸음·후진도 몸의 방향 대신 실제 수평 이동을 표시한다. 미세한 정지 떨림은 제외한다.
    if (_minimap && IsValid(_model) && _model->IsHeadingUp() && velocity.SizeSquared2D()>25.0F)
    {
        direction=velocity.GetSafeNormal2D();
    }
    return RotateMapOffset(FVector2D(direction.Y,-direction.X).GetSafeNormal());
}
FVector2D URegionMapWidget::GetOrientationButtonCenter() const
{
    return GetMapOrigin()+FVector2D(GetMapSize()+16,GetMapSize()*.88);
}
FBox2D URegionMapWidget::GetOrientationOptionsBounds() const
{
    auto const area=GetCachedGeometry().GetLocalSize();
    auto const y=GetMapOrigin().Y+GetMapSize()+(_minimap ? 0 : 108);
    return FBox2D(FVector2D(24,y),FVector2D(FMath::Min(area.X-24,500.0),y+34));
}
float URegionMapWidget::GetMapSize() const
{
    auto const size=GetCachedGeometry().GetLocalSize();
    if (_minimap)
    {
        return FMath::Max(1.0F,float(FMath::Min(size.X-54,size.Y-24)));
    }
    return FMath::Max(80.0F,float(FMath::Min(size.X-(size.X>size.Y ? 310 : 40),size.Y-310)));
}
FVector2D URegionMapWidget::GetMapOrigin() const
{
    if (_minimap)
    {
        return FVector2D::ZeroVector;
    }
    auto const size=GetCachedGeometry().GetLocalSize();
    return {(size.X-(size.X>size.Y ? 270 : 0)-GetMapSize())*.5,130};
}
void URegionMapWidget::FitMap()
{
    _zoom=1;
    _center={.5,.5};
}
void URegionMapWidget::CenterOnPlayer()
{
    TObjectPtr<APawn> const pawn=GetOwningPlayerPawn();
    if (IsValid(_model) && IsValid(_model->GetData()) && IsValid(pawn))
    {
        _center=_model->GetData()->WorldToUV(pawn->GetActorLocation());
        if (!_minimap)
        {
            _zoom=FMath::Max(_zoom,2.5F);
            auto const half=.5/_zoom;
            _center.X=FMath::Clamp(_center.X,half,1-half);
            _center.Y=FMath::Clamp(_center.Y,half,1-half);
        }
    }
}
void URegionMapWidget::ChangeZoom(float const factor)
{
    if (_minimap)
    {
        _miniWidth=FMath::Clamp(_miniWidth/factor,4000.0F,16000.0F);
    }
    else
    {
        _zoom=FMath::Clamp(_zoom*factor,1.0F,8.0F);
        if (_zoom<=1)
        {
            _center={.5,.5};
        }
        auto const half=.5/_zoom;
        _center.X=FMath::Clamp(_center.X,half,1-half);
        _center.Y=FMath::Clamp(_center.Y,half,1-half);
    }
}
int32 URegionMapWidget::NativePaint(FPaintArgs const& args,FGeometry const& geometry,FSlateRect const& cullingRect,FSlateWindowElementList& elements,int32 layer,FWidgetStyle const& style,bool const enabled) const
{
    layer=Super::NativePaint(args,geometry,cullingRect,elements,layer,style,enabled);
    auto const area=geometry.GetLocalSize();
    auto const origin=GetMapOrigin();
    auto const side=GetMapSize();
    FLinearColor const gold(.95F,.74F,.26F);
    auto const box=[&](FVector2D const& p,FVector2D const& size,FLinearColor const& color)
    {
        FSlateDrawElement::MakeBox(elements,layer++,geometry.ToPaintGeometry(size,FSlateLayoutTransform(p)),FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")),ESlateDrawEffect::None,color);
    };
    auto const line=[&](TArray<FVector2D> const& points,FLinearColor const& color,float const width)
    {
        FSlateDrawElement::MakeLines(elements,layer++,geometry.ToPaintGeometry(),points,ESlateDrawEffect::None,color,true,width);
    };
    auto const text=[&](FVector2D const& p,FString const& value,int32 const size,FLinearColor const& color)
    {
        FSlateDrawElement::MakeText(elements,layer++,geometry.ToPaintGeometry(FSlateLayoutTransform(p)),value,FSlateFontInfo(_font,size),ESlateDrawEffect::None,color);
    };
    auto const circle=[&](FVector2D const& p,float const radius,FLinearColor const& color,float const width)
    {
        TArray<FVector2D> points;
        for (int32 i=0;i<=48;++i)
        {
            auto const a=2*PI*i/48;
            points.Add(p+FVector2D(FMath::Cos(a),FMath::Sin(a))*radius);
        }
        line(points,color,width);
    };
    if (!_minimap)
    {
        box({0,0},area,FLinearColor(.012F,.025F,.045F,.98F));
        text({24,22},TEXT("월드맵 · 현재 지역"),22,gold);
        float const buttonWidth=float((area.X-48)/6);
        TArray<FString> const buttons{TEXT("＋"),TEXT("－"),TEXT("내 위치"),TEXT("전체 보기"),TEXT("지점 지우기"),TEXT("닫기")};
        for (int32 i=0;i<buttons.Num();++i)
        {
            box({24+i*buttonWidth,70},{buttonWidth-6,38},FLinearColor(.12F,.19F,.25F));
            FSlateFontInfo const font(_font,14);
            auto const measured=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(buttons[i],font);
            text({24+i*buttonWidth+(buttonWidth-6-measured.X)*.5,78},buttons[i],14,FLinearColor::White);
        }
    }
    if (!IsValid(_model) || !IsValid(_model->GetData()) || !IsValid(_model->GetData()->_texture))
    {
        text(origin+FVector2D(15,30),TEXT("이 지역의 지도 데이터가 없습니다."),14,gold);
        return layer;
    }
    auto const data=_model->GetData();
    auto const span=_minimap ? _miniWidth/data->_worldSize : 1/_zoom;
    auto const toScreen=[&](FVector const& world)
    {
        return origin+(RotateMapOffset(data->WorldToUV(world)-_center)/span+FVector2D(.5,.5))*side;
    };
    elements.PushClip(FSlateClippingZone(geometry.MakeChild(FVector2D(side),FSlateLayoutTransform(origin))));
    FSlateBrush brush;
    brush.DrawAs=ESlateBrushDrawType::Image;
    if (_minimap)
    {
        brush.SetResourceObject(_material);
    }
    else
    {
        brush.SetResourceObject(data->_texture);
        brush.SetUVRegion(FBox2f(FVector2f(_center-FVector2D(span*.5)),FVector2f(_center+FVector2D(span*.5))));
    }
    brush.ImageSize=FVector2D(side);
    FSlateDrawElement::MakeBox(elements,layer++,geometry.ToPaintGeometry(FVector2D(side),FSlateLayoutTransform(origin)),&brush);
    auto const visible=[&](FVector2D const& p)
    {
        return _minimap ? FVector2D::Distance(p,origin+FVector2D(side*.5))<side*.45 : p.X>origin.X+7 && p.Y>origin.Y+7 && p.X<origin.X+side-7 && p.Y<origin.Y+side-7;
    };
    for (auto const& marker : _model->GetMarkers())
    {
        auto const p=toScreen(marker._location);
        if (visible(p) && (marker._training ? _showTraining : _showNPC))
        {
            auto const color=marker._training ? FLinearColor(1,.48F,.25F) : FLinearColor(.25F,.8F,1);
            box(p-FVector2D(4),FVector2D(8),FLinearColor(.015F,.03F,.04F));
            box(p-FVector2D(2.5),FVector2D(5),color);
            if (!_minimap && _zoom>=2)
            {
                text(p+FVector2D(8,-8),marker._name,11,color);
            }
        }
    }
    if (_model->HasWaypoint())
    {
        auto p=toScreen(_model->GetWaypoint());
        if (_minimap)
        {
            auto const middle=origin+FVector2D(side*.5);
            p=middle+(p-middle).GetSafeNormal()*FMath::Min((p-middle).Size(),double(side*.43));
        }
        if (visible(p))
        {
            circle(p,7,FLinearColor(.95F,.4F,1),2);
            line({p+FVector2D(-10,0),p+FVector2D(10,0)},FLinearColor(.95F,.4F,1),1);
            line({p+FVector2D(0,-10),p+FVector2D(0,10)},FLinearColor(.95F,.4F,1),1);
        }
    }
    TObjectPtr<APawn> const pawn=GetOwningPlayerPawn();
    if (IsValid(pawn))
    {
        auto const p=toScreen(pawn->GetActorLocation());
        if (visible(p))
        {
            auto const forward=GetPlayerMapDirection();
            FVector2D const right(forward.Y,-forward.X);
            line({p-forward*6+right*5,p+forward*9,p-forward*6-right*5,p-forward*3,p-forward*6+right*5},gold,2.7F);
            TObjectPtr<APlayerCameraManager> const camera=IsValid(GetOwningPlayer()) ? GetOwningPlayer()->PlayerCameraManager : nullptr;
            if (_minimap && IsValid(camera))
            {
                auto const angle=FMath::DegreesToRadians(camera->GetCameraRotation().Yaw);
                for (float const offset : {-.4F,.4F})
                {
                    line({p,p+RotateMapOffset(FVector2D(FMath::Sin(angle+offset),-FMath::Cos(angle+offset)))*side*.3},FLinearColor(.4F,.8F,1,.45F),1);
                }
            }
        }
    }
    elements.PopClip();
    if (_minimap)
    {
        circle(origin+FVector2D(side*.5),side*.49,gold,2);
        auto const north=origin+FVector2D(side*.5)+RotateMapOffset(FVector2D(0,-side*.43));
        text(north-FVector2D(5,8),TEXT("N"),12,gold);
        auto const button=GetOrientationButtonCenter();
        constexpr float radius=24;
        FSlateBrush compass;
        compass.DrawAs=ESlateBrushDrawType::Image;
        compass.SetResourceObject(_compassTexture);
        compass.ImageSize=FVector2D(radius*2);
        auto const hovered=geometry.AbsoluteToLocal(FSlateApplication::Get().GetCursorPos());
        auto const tint=FVector2D::Distance(hovered,button)<=radius ? FLinearColor(1.15F,1.15F,1.15F) : FLinearColor::White;
        FSlateDrawElement::MakeBox(elements,layer++,geometry.ToPaintGeometry(FVector2D(radius*2),FSlateLayoutTransform(button-FVector2D(radius))),&compass,ESlateDrawEffect::None,tint);
        auto const label=_model->IsHeadingUp() ? TEXT("캐릭터 기준") : TEXT("북쪽 고정");
        auto const measured=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(label,FSlateFontInfo(_font,10));
        text(origin+FVector2D((side-measured.X)*.5,side+1),label,10,gold);
        if (_model->HasWaypoint())
        {
            text(origin+FVector2D(side*.5-17,side*.8),FString::Printf(TEXT("%.0fm"),_model->DistanceToWaypoint()),10,FLinearColor(.95F,.65F,1));
        }
    }
    else
    {
        auto const options=GetOrientationOptionsBounds();
        text(options.Min-FVector2D(0,20),TEXT("미니맵 방향 · 월드맵은 북쪽 고정"),12,gold);
        auto const half=options.GetSize().X*.5;
        for (int32 i=0;i<2;++i)
        {
            auto const selected=_model->IsHeadingUp()==(i==1);
            auto const p=options.Min+FVector2D(half*i,0);
            auto const selectedColor=FLinearColor::FromSRGBColor(FColor(237,199,105));
            FSlateRoundedBoxBrush const background(selected ? selectedColor : FLinearColor(.025F,.055F,.09F),6.0F,selected ? gold : FLinearColor(.32F,.4F,.48F),1.5F);
            FSlateDrawElement::MakeBox(elements,layer++,geometry.ToPaintGeometry(FVector2D(half-6,34),FSlateLayoutTransform(p)),&background,ESlateDrawEffect::None,background.GetTint(style));
            auto const foreground=selected ? FLinearColor(.018F,.03F,.045F) : FLinearColor(.88F,.9F,.93F);
            auto const radio=p+FVector2D(19,17);
            circle(radio,7,foreground,1.2F);
            if (selected)
            {
                circle(radio,3,foreground,3.0F);
            }
            FString const label=i==0 ? TEXT("북쪽 고정") : TEXT("캐릭터 기준");
            auto const measured=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(label,FSlateFontInfo(_font,13));
            text(p+FVector2D(33+(half-39-measured.X)*.5,(34-measured.Y)*.5),label,13,foreground);
        }
        text(origin+FVector2D(8,8),TEXT("N ↑"),14,gold);
        auto const y=origin.Y+side+10;
        text({24,y},data->_title+TEXT(" · 북쪽 고정"),14,gold);
        auto const distance=_model->HasWaypoint() ? FString::Printf(TEXT("목적지 %.0fm · "),_model->DistanceToWaypoint()) : FString();
        text({24,y+25},distance+TEXT("클릭: 목적지  /  드래그: 이동  /  휠: 확대·축소"),12,FLinearColor(.8F,.85F,.9F));
        if (area.X>area.Y)
        {
            float const x=float(area.X-255);
            text({x,145},TEXT("표시 항목"),18,gold);
            text({x,190},_showNPC ? TEXT("☑ 주민") : TEXT("□ 주민"),15,FLinearColor(.25F,.8F,1));
            text({x,232},_showTraining ? TEXT("☑ 훈련 지점") : TEXT("□ 훈련 지점"),15,FLinearColor(1,.48F,.25F));
            text({x,295},TEXT("노랑 · 내 위치와 방향"),13,gold);
            text({x,325},TEXT("보라 · 지정한 목적지"),13,FLinearColor(.95F,.4F,1));
            text({x,375},TEXT("목적지는 직선 거리 안내입니다."),11,FLinearColor(.7F,.75F,.8F));
            text({x,400},TEXT("자동 이동은 하지 않습니다."),11,FLinearColor(.7F,.75F,.8F));
        }
        else
        {
            text({24,y+50},_showNPC ? TEXT("[켜짐] 주민") : TEXT("[꺼짐] 주민"),13,FLinearColor(.25F,.8F,1));
            text({area.X*.5,y+50},_showTraining ? TEXT("[켜짐] 훈련 지점") : TEXT("[꺼짐] 훈련 지점"),13,FLinearColor(1,.48F,.25F));
        }
    }
    return layer;
}
FReply URegionMapWidget::Press(FGeometry const& geometry,FPointerEvent const& event)
{
    auto const local=geometry.AbsoluteToLocal(event.GetScreenSpacePosition());
    if (_minimap)
    {
        if (IsValid(_model) && FVector2D::Distance(local,GetOrientationButtonCenter())<=24.0)
        {
            _model->SetHeadingUp(!_model->IsHeadingUp());
            return FReply::Handled();
        }
        _toggleRequested.ExecuteIfBound();
        return FReply::Handled();
    }
    auto const p=geometry.AbsoluteToLocal(event.GetScreenSpacePosition());
    auto const area=geometry.GetLocalSize();
    auto const options=GetOrientationOptionsBounds();
    if (IsValid(_model) && options.IsInside(p))
    {
        _model->SetHeadingUp(p.X>=options.GetCenter().X);
        return FReply::Handled();
    }
    if (p.Y>=70 && p.Y<=108)
    {
        int32 const button=FMath::FloorToInt((p.X-24)/((area.X-48)/6));
        if (button==0)
        {
            ChangeZoom(1.35F);
        }
        else if (button==1)
        {
            ChangeZoom(1/1.35F);
        }
        else if (button==2)
        {
            CenterOnPlayer();
        }
        else if (button==3)
        {
            FitMap();
        }
        else if (button==4 && IsValid(_model))
        {
            _model->ClearWaypoint();
        }
        else if (button==5)
        {
            _toggleRequested.ExecuteIfBound();
        }
        return FReply::Handled();
    }
    if (area.X>area.Y && p.X>area.X-260)
    {
        if (p.Y>=180 && p.Y<225)
        {
            _showNPC=!_showNPC;
        }
        if (p.Y>=225 && p.Y<270)
        {
            _showTraining=!_showTraining;
        }
        return FReply::Handled();
    }
    if (area.X<=area.Y && p.Y>GetMapOrigin().Y+GetMapSize()+50 && p.Y<GetMapOrigin().Y+GetMapSize()+80)
    {
        if (p.X<area.X*.5)
        {
            _showNPC=!_showNPC;
        }
        else
        {
            _showTraining=!_showTraining;
        }
        return FReply::Handled();
    }
    auto const relative=p-GetMapOrigin();
    if (relative.X>=0 && relative.Y>=0 && relative.X<GetMapSize() && relative.Y<GetMapSize())
    {
        _pointerStart=p;
        _lastPointer=p;
        _dragging=true;
        _moved=false;
        return FReply::Handled().CaptureMouse(TakeWidget());
    }
    return FReply::Handled();
}
FReply URegionMapWidget::Move(FGeometry const& geometry,FPointerEvent const& event)
{
    if (_dragging)
    {
        auto const p=geometry.AbsoluteToLocal(event.GetScreenSpacePosition());
        _moved|=FVector2D::Distance(p,_pointerStart)>6;
        if (_moved)
        {
            _center-=(p-_lastPointer)/GetMapSize()/_zoom;
            auto const half=.5/_zoom;
            _center.X=FMath::Clamp(_center.X,half,1-half);
            _center.Y=FMath::Clamp(_center.Y,half,1-half);
        }
        _lastPointer=p;
    }
    return FReply::Handled();
}
FReply URegionMapWidget::Release(FGeometry const& geometry,FPointerEvent const& event)
{
    if (_dragging && !_moved && IsValid(_model) && IsValid(_model->GetData()))
    {
        auto const p=geometry.AbsoluteToLocal(event.GetScreenSpacePosition());
        auto const uv=_center+((p-GetMapOrigin())/GetMapSize()-FVector2D(.5,.5))/_zoom;
        if (uv.X>=0 && uv.Y>=0 && uv.X<=1 && uv.Y<=1)
        {
            auto location=_model->GetData()->UVToWorld(uv);
            for (auto const& marker : _model->GetMarkers())
            {
                if ((marker._training ? _showTraining : _showNPC) && FVector2D::Distance(_model->GetData()->WorldToUV(marker._location),uv)*GetMapSize()*_zoom<12)
                {
                    location=marker._location;
                    break;
                }
            }
            _model->SetWaypoint(location);
        }
    }
    _dragging=false;
    return FReply::Handled().ReleaseMouseCapture();
}
FReply URegionMapWidget::NativeOnMouseButtonDown(FGeometry const& geometry,FPointerEvent const& event) { return Press(geometry,event); }
FReply URegionMapWidget::NativeOnMouseMove(FGeometry const& geometry,FPointerEvent const& event) { return Move(geometry,event); }
FReply URegionMapWidget::NativeOnMouseButtonUp(FGeometry const& geometry,FPointerEvent const& event) { return Release(geometry,event); }
FReply URegionMapWidget::NativeOnTouchStarted(FGeometry const& geometry,FPointerEvent const& event) { return Press(geometry,event); }
FReply URegionMapWidget::NativeOnTouchMoved(FGeometry const& geometry,FPointerEvent const& event) { return Move(geometry,event); }
FReply URegionMapWidget::NativeOnTouchEnded(FGeometry const& geometry,FPointerEvent const& event) { return Release(geometry,event); }
void URegionMapWidget::NativeOnMouseCaptureLost(FCaptureLostEvent const& event)
{
    Super::NativeOnMouseCaptureLost(event);
    _dragging=false;
}
FReply URegionMapWidget::NativeOnMouseWheel(FGeometry const& geometry,FPointerEvent const& event)
{
    ChangeZoom(FMath::Pow(1.25F,event.GetWheelDelta()));
    return FReply::Handled();
}
