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

MMO_API TArray<FCameraSetting> GetCameraSettings();

MMO_API TArray<FString> GetCameraSettingChoices(FName const id);
MMO_API TMap<FName, float> GetLegacyCameraExtensions();
