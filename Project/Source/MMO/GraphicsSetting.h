#pragma once
#include "CoreMinimal.h"

struct FGraphicsSetting
{
	FName _id;
	FString _label;
	FString _description;
	int32 _page;
	float _minimum;
	float _maximum;
	float _step;
	float _default;
	bool _character;
};

TArray<FGraphicsSetting> const& GetGraphicsSettings();
FString GetGraphicsStyleName(int32 const style);
TArray<FString> GetGraphicsChoices(FName const id);
