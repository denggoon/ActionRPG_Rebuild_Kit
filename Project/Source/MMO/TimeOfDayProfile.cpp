#include "TimeOfDayProfile.h"

TArray<FTODSetting> const& GetTODSettings()
{
	static TArray<FTODSetting> const settings = {
#define TOD_SETTING(id, label, group, minimum, maximum, step, initial, description) {TEXT(#id), TEXT(label), TEXT(group), minimum, maximum, step, initial, TEXT(description)},
#include "TimeOfDaySettings.inl"
#undef TOD_SETTING
	};
	return settings;
}

TMap<FName, float> GetTODDefaults()
{
	TMap<FName, float> values;
	for (auto const& setting : GetTODSettings())
	{
		values.Add(setting._id, setting._default);
	}
	for (auto const& color : GetTODColors())
	{
		for (auto const phase : {FName(TEXT("Dawn")), FName(TEXT("Dusk"))})
		{
			auto const source = phase == TEXT("Dawn") ? color._dawn : color._dusk;
			auto const gain = FMath::Max(1.0F, FMath::Max3(source.R, source.G, source.B));
			SetTODColor(values, TODColorKey(color._id, phase), source / gain, gain);
		}
	}
	return values;
}

bool ValidateTODSettings(TMap<FName, float> const& values, FString& error)
{
	error.Reset();
	if (values.Num() != GetTODSettings().Num() + GetTODColors().Num() * 8)
	{
		error = TEXT("TOD 설정 항목이 누락되었거나 지원하지 않는 항목이 있습니다.");
		return false;
	}
	for (auto const& setting : GetTODSettings())
	{
		if (!values.Contains(setting._id) || !FMath::IsFinite(values[setting._id])
			|| values[setting._id] < setting._minimum || values[setting._id] > setting._maximum)
		{
			error = setting._label + TEXT(" 값이 허용 범위를 벗어났습니다.");
			return false;
		}
	}
    for (auto const key : {FName(TEXT("WeatherMode")), FName(TEXT("WeatherQuality")), FName(TEXT("WeatherShelter")), FName(TEXT("WaterEnabled")), FName(TEXT("WaterCharacter")), FName(TEXT("WaterDepthEnabled"))})
    {
        if (!FMath::IsNearlyEqual(values[key], FMath::RoundToFloat(values[key])))
        {
            error = TEXT("날씨 종류·품질·차단·수면 토글 항목은 정수여야 합니다.");
            return false;
        }
    }
	for (auto const& color : GetTODColors())
	{
		for (auto const phase : {FName(TEXT("Dawn")), FName(TEXT("Dusk"))})
		{
			for (TCHAR const channel : {TEXT('R'), TEXT('G'), TEXT('B'), TEXT('I')})
			{
				auto const key = TODColorChannel(TODColorKey(color._id, phase), channel);
				auto const maximum = channel == TEXT('I') ? 5.0F : 1.0F;
				if (!values.Contains(key) || !FMath::IsFinite(values[key]) || values[key] < 0 || values[key] > maximum)
				{
					error = TEXT("색상 또는 밝기 배율의 값이 허용 범위를 벗어났습니다.");
					return false;
				}
			}
		}
	}
	return true;
}

UTimeOfDayProfile::UTimeOfDayProfile()
	: _settings(GetTODDefaults())
{
	auto& curve = *_daylightCurve.GetRichCurve();
	for (auto const& point : {FVector2D(0, 0), FVector2D(0.12, 0.65), FVector2D(0.25, 1), FVector2D(0.75, 1), FVector2D(0.88, 0.65), FVector2D(1, 0)})
	{
		auto const key = curve.AddKey(point.X, point.Y);
		curve.SetKeyInterpMode(key, RCIM_Cubic);
	}
	curve.AutoSetTangents();
}

float UTimeOfDayProfile::EvaluateDaylight(double const hour, TMap<FName, float> const& values) const
{
	auto const start = values[TEXT("Sunrise")];
	auto const end = values[TEXT("Sunset")];
	if (hour <= start || hour >= end)
	{
		return 0;
	}
	return FMath::Clamp(_daylightCurve.GetRichCurveConst()->Eval((hour - start) / (end - start)), 0.0F, 1.0F);
}

FTODPhaseWeights UTimeOfDayProfile::EvaluatePhases(double const hour, TMap<FName, float> const& values) const
{
	auto const cyclicHour = FMath::Fmod(FMath::Fmod(hour, 24.0) + 24.0, 24.0);
	auto const window = [cyclicHour](double const center)
	{
		// 자정을 넘기는 일출·일몰 설정에서도 같은 곡선으로 연결한다.
		auto const distance = FMath::Abs(FMath::Fmod(cyclicHour - center + 36.0, 24.0) - 12.0);
		auto const position = FMath::Clamp(1.0 - distance / 2.0, 0.0, 1.0);
		return static_cast<float>(position * position * (3.0 - 2.0 * position));
	};
	auto const dawn = window(values[TEXT("Sunrise")] + 0.25);
	auto const dusk = window(values[TEXT("Sunset")] - 0.25);
	auto const total = dawn + dusk;
	auto const twilight = FMath::Max(dawn, dusk);
	auto const daylight = EvaluateDaylight(cyclicHour, values);
	FTODPhaseWeights weights;
	weights._dawn = total > 0 ? twilight * dawn / total : 0;
	weights._dusk = total > 0 ? twilight * dusk / total : 0;
	weights._day = (1 - twilight) * daylight;
	weights._night = (1 - twilight) * (1 - daylight);
	return weights;
}
