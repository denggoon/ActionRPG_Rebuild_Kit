#include "DisplayWindowPolicy.h"

FIntPoint FDisplayWindowPolicy::FitWindow(FIntPoint const display, FIntPoint const available, bool const portrait)
{
	constexpr auto ratio = 0.8;
	auto const aspect = portrait ? FIntPoint(9, 16) : FIntPoint(16, 9);
	auto const width = FMath::Min(FMath::FloorToInt(display.X * ratio), available.X);
	auto const height = FMath::Min(FMath::FloorToInt(display.Y * ratio), available.Y);
	// 두 축의 제한 안에서 정수 픽셀로 화면 비율을 유지한다.
	auto const units = FMath::Max(1, FMath::Min(width / aspect.X, height / aspect.Y));
	return aspect * units;
}

FVector2D FDisplayWindowPolicy::HudCanvas(FVector2D const viewport, float const minimumWidth, float const maximumScale)
{
	auto const scale = FMath::Min(viewport.X / minimumWidth, double(FMath::Max(maximumScale, .001F)));
	return viewport / FMath::Max(scale, .001);
}
