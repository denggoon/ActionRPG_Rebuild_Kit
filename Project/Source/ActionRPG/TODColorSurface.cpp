#include "TODColorSurface.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Input/Reply.h"

class STODColorSurface : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(STODColorSurface) {}
		SLATE_ARGUMENT(TWeakObjectPtr<UTODColorSurface>, Owner)
	SLATE_END_ARGS()
	void Construct(FArguments const& args) { _owner = args._Owner; }
	virtual FVector2D ComputeDesiredSize(float const scale) const override
	{
		return {_owner.IsValid() && _owner->_hueStrip ? 24.0 : 300.0, 250.0};
	}
	virtual int32 OnPaint(FPaintArgs const& args, FGeometry const& geometry, FSlateRect const& culling,
		FSlateWindowElementList& elements, int32 const layer, FWidgetStyle const& style, bool const enabled) const override
	{
		if (!_owner.IsValid())
		{
			return layer;
		}
		auto const size = geometry.GetLocalSize();
		if (_owner->_hueStrip)
		{
			TArray<FSlateGradientStop> stops;
			for (int32 index = 0; index <= 6; ++index)
			{
				auto const rgb = FLinearColor(index == 6 ? 0 : index * 60.0F, 1, 1).HSVToLinearRGB();
				stops.Add(FSlateGradientStop(FVector2f(0, size.Y * index / 6), rgb));
			}
			FSlateDrawElement::MakeGradient(elements, layer, geometry.ToPaintGeometry(), stops, Orient_Horizontal);
		}
		else
		{
			auto const hueColor = FLinearColor(_owner->_hue, 1, 1).HSVToLinearRGB();
			FSlateDrawElement::MakeGradient(elements, layer, geometry.ToPaintGeometry(),
				{FSlateGradientStop(FVector2f::ZeroVector, FLinearColor::White), FSlateGradientStop(FVector2f(size.X, 0), hueColor)}, Orient_Vertical);
			FSlateDrawElement::MakeGradient(elements, layer + 1, geometry.ToPaintGeometry(),
				{FSlateGradientStop(FVector2f::ZeroVector, FLinearColor(0, 0, 0, 0)), FSlateGradientStop(FVector2f(0, size.Y), FLinearColor::Black)}, Orient_Horizontal);
		}
		auto const position = _owner->_hueStrip ? FVector2f(size.X / 2, size.Y * _owner->_hue / 360)
			: FVector2f(size.X * _owner->_saturation, size.Y * (1 - _owner->_value));
		TArray<FVector2f> circle;
		for (int32 index = 0; index <= 24; ++index)
		{
			auto const angle = index * 2.0F * PI / 24;
			circle.Add(position + FVector2f(FMath::Cos(angle), FMath::Sin(angle)) * 6);
		}
		FSlateDrawElement::MakeLines(elements, layer + 2, geometry.ToPaintGeometry(), circle, ESlateDrawEffect::None, FLinearColor::White, true, 2);
		return layer + 2;
	}
	virtual FReply OnMouseButtonDown(FGeometry const& geometry, FPointerEvent const& event) override
	{
		if (event.GetEffectingButton() == EKeys::LeftMouseButton)
		{
			Select(geometry, event);
			return FReply::Handled().CaptureMouse(SharedThis(this));
		}
		return FReply::Unhandled();
	}
	virtual FReply OnMouseMove(FGeometry const& geometry, FPointerEvent const& event) override
	{
		if (HasMouseCapture())
		{
			Select(geometry, event);
			return FReply::Handled();
		}
		return FReply::Unhandled();
	}
	virtual FReply OnMouseButtonUp(FGeometry const& geometry, FPointerEvent const& event) override
	{
		if (HasMouseCapture() && event.GetEffectingButton() == EKeys::LeftMouseButton)
		{
			return FReply::Handled().ReleaseMouseCapture();
		}
		return FReply::Unhandled();
	}
	virtual FReply OnTouchStarted(FGeometry const& geometry, FPointerEvent const& event) override
	{
		Select(geometry, event);
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}
	virtual FReply OnTouchMoved(FGeometry const& geometry, FPointerEvent const& event) override
	{
		Select(geometry, event);
		return FReply::Handled();
	}
	virtual FReply OnTouchEnded(FGeometry const& geometry, FPointerEvent const& event) override
	{
		return FReply::Handled().ReleaseMouseCapture();
	}
private:
	TWeakObjectPtr<UTODColorSurface> _owner;
	void Select(FGeometry const& geometry, FPointerEvent const& event)
	{
		if (!_owner.IsValid())
		{
			return;
		}
		auto const size = geometry.GetLocalSize();
		auto const position = geometry.AbsoluteToLocal(event.GetScreenSpacePosition());
		auto const x = FMath::Clamp(static_cast<float>(position.X / FMath::Max(1.0, size.X)), 0.0F, 1.0F);
		auto const y = FMath::Clamp(static_cast<float>(position.Y / FMath::Max(1.0, size.Y)), 0.0F, 1.0F);
		if (_owner->_hueStrip)
		{
			_owner->_hue = FMath::Min(359.999F, y * 360);
		}
		else
		{
			_owner->_saturation = x;
			_owner->_value = 1 - y;
		}
		Invalidate(EInvalidateWidgetReason::Paint);
		_owner->_changed.ExecuteIfBound(_owner->_hue, _owner->_saturation, _owner->_value);
	}
};

TSharedRef<SWidget> UTODColorSurface::RebuildWidget()
{
	_surface = SNew(STODColorSurface).Owner(TWeakObjectPtr<UTODColorSurface>(this));
	return _surface.ToSharedRef();
}

void UTODColorSurface::ReleaseSlateResources(bool const children)
{
	Super::ReleaseSlateResources(children);
	_surface.Reset();
}

void UTODColorSurface::SetHSV(float const hue, float const saturation, float const value)
{
	_hue = hue;
	_saturation = saturation;
	_value = value;
	if (_surface.IsValid())
	{
		_surface->Invalidate(EInvalidateWidgetReason::Paint);
	}
}
