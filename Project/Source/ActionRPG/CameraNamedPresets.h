#pragma once
#include "CoreMinimal.h"

struct FCameraNamedPreset
{
	FString _name;
	TMap<FName, float> _values;
	TMap<FName, float> _draft;
	bool _builtIn = false;
};

struct FCameraNamedPresets
{
	static TMap<FName, float> Imported(TMap<FName, float> const& baseline);
	static TMap<FName, float> HighAngle(TMap<FName, float> const& baseline);
	static TArray<FCameraNamedPreset> BuiltIns(TMap<FName, float> const& defaults, TMap<FName, float> const& legacy);
	static bool ValidateName(FString const& name, TArray<FCameraNamedPreset> const& presets, int32 const ignored, FString& error);
	static bool Save(FString const& path, TArray<FCameraNamedPreset> const& presets, FString& error);
	static bool Load(FString const& path, TArray<FCameraNamedPreset>& presets, FString& error);
};
