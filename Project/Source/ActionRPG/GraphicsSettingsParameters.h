#pragma once
#include "CoreMinimal.h"

namespace GraphicsParameters
{
	inline TArray<TPair<FName, FName>> const& BackgroundScalars()
	{
		static TArray<TPair<FName, FName>> const values = {
			{TEXT("ToonIntensity"), TEXT("Blend Intensity")},
			{TEXT("BackgroundThreshold"), TEXT("Treshold")},
			{TEXT("BackgroundContrast"), TEXT("Contrast")},
			{TEXT("BackgroundMin"), TEXT("Min")},
			{TEXT("BackgroundMax"), TEXT("Max")},
			{TEXT("BackgroundLightBlend"), TEXT("Light Blend Amount")},
			{TEXT("BackgroundDarkBlend"), TEXT("Dark Blend Amount")}};
		return values;
	}

	inline TArray<TPair<FName, FName>> const& BackgroundColors()
	{
		static TArray<TPair<FName, FName>> const values = {{TEXT("BackgroundLight"), TEXT("Light Tint")}, {TEXT("BackgroundDark"), TEXT("Dark Tint")}};
		return values;
	}

	inline TArray<TPair<FName, FName>> const& CharacterColors()
	{
		static TArray<TPair<FName, FName>> const values = {{TEXT("PcLight"), TEXT("LightTint")}, {TEXT("PcShadow"), TEXT("ShadowTint")}, {TEXT("PcDirection"), TEXT("LightDirection")}};
		return values;
	}

	inline void StoreColor(TMap<FName, float>& values, FName const prefix, FLinearColor const color)
	{
		values.Add(FName(*(prefix.ToString() + TEXT("R"))), color.R);
		values.Add(FName(*(prefix.ToString() + TEXT("G"))), color.G);
		values.Add(FName(*(prefix.ToString() + TEXT("B"))), color.B);
	}

	inline FLinearColor ReadColor(TMap<FName, float> const& values, FName const prefix, float const alpha = 1)
	{
		return FLinearColor(values.FindRef(FName(*(prefix.ToString() + TEXT("R")))), values.FindRef(FName(*(prefix.ToString() + TEXT("G")))), values.FindRef(FName(*(prefix.ToString() + TEXT("B")))), alpha);
	}
}
