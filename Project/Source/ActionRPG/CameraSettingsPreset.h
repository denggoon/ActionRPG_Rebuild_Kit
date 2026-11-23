#pragma once
#include "CoreMinimal.h"

struct ACTIONRPG_API FCameraSettingsPreset
{
	static bool MigrateOcclusionDisplay(TMap<FName, float>& values, FString& error);
	static bool Validate(TMap<FName, float> const& values, FString& error);
	static bool Save(FString const& path, TMap<FName, float> const& values, FString& error);
	static bool Load(FString const& path, TMap<FName, float>& values, FString& error);
	static bool ChooseFile(bool const save, FString& path, FString& error, FString const& kind = TEXT("카메라"), FString const& folder = TEXT("CameraPresets"));
};
