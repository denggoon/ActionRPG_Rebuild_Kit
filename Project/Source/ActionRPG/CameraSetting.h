#pragma once
#include "CoreMinimal.h"

struct FCameraSetting
{
	FName _id;
	FString _label;
	FString _group;
	float _minimum;
	float _maximum;
	float _step;
	FString _description;
};

ACTIONRPG_API TArray<FCameraSetting> GetCameraSettings();

ACTIONRPG_API TArray<FString> GetCameraSettingChoices(FName const id);
ACTIONRPG_API TMap<FName, float> GetLegacyCameraExtensions();
