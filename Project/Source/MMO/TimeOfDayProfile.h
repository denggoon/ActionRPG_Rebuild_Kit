#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Curves/CurveFloat.h"
#include "TimeOfDayProfile.generated.h"

class UMaterialInterface;

struct MMO_API FTODPhaseWeights
{
	float _day = 0;
	float _dawn = 0;
	float _dusk = 0;
	float _night = 1;
};

struct MMO_API FTODSetting
{
	FName _id;
	FString _label;
	FString _group;
	float _minimum;
	float _maximum;
	float _step;
	float _default;
	FString _description;
};

struct MMO_API FTODColorSetting
{
	FName _id;
	FString _label;
	FLinearColor _dawn;
	FLinearColor _dusk;
	FString _description;
};

MMO_API TArray<FTODColorSetting> const& GetTODColors();
MMO_API FName TODColorKey(FName const id, FName const phase);
MMO_API FName TODColorChannel(FName const key, TCHAR const channel);
MMO_API void SetTODColor(TMap<FName, float>& values, FName const key, FLinearColor const& color, float const gain);
MMO_API FLinearColor GetTODColorBase(TMap<FName, float> const& values, FName const key);
MMO_API FLinearColor GetTODColor(TMap<FName, float> const& values, FName const id, FName const phase);
MMO_API bool UpgradeTODSettings(TMap<FName, float>& values, FString& error);
MMO_API TArray<FTODSetting> const& GetTODSettings();
MMO_API TMap<FName, float> GetTODDefaults();
MMO_API bool ValidateTODSettings(TMap<FName, float> const& values, FString& error);

UCLASS(BlueprintType)
class MMO_API UTimeOfDayProfile : public UDataAsset
{
	GENERATED_BODY()
public:
	UTimeOfDayProfile();
	UPROPERTY(EditAnywhere, Category="TOD") TObjectPtr<UMaterialInterface> _presentationMaterial;
	UPROPERTY(EditAnywhere, Category="TOD") TMap<FName, float> _settings;
	// 일출·일몰 사이의 정규화된 진행률을 낮 밝기로 변환한다.
	UPROPERTY(EditAnywhere, Category="TOD") FRuntimeFloatCurve _daylightCurve;
	float EvaluateDaylight(double const hour, TMap<FName, float> const& values) const;
	FTODPhaseWeights EvaluatePhases(double const hour, TMap<FName, float> const& values) const;
};
