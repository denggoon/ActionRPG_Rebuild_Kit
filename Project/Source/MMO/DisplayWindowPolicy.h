#pragma once
#include "CoreMinimal.h"

struct MMO_API FDisplayWindowPolicy
{
	static FIntPoint FitWindow(FIntPoint const display, FIntPoint const available, bool const portrait);
	static FVector2D HudCanvas(FVector2D const viewport, float const minimumWidth, float const maximumScale);
};
