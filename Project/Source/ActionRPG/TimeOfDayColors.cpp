#include "TimeOfDayProfile.h"

TArray<FTODColorSetting> const& GetTODColors()
{
	static TArray<FTODColorSetting> const colors = {
        {TEXT("Foam"), TEXT("물가·거품"), {1,1,1}, {1,1,1}, TEXT("수면 가장자리와 거품의 색입니다. 아래 수면 색상에서 조명 영향과 반사를 따로 조절합니다.")},
		{TEXT("Sun"), TEXT("태양빛"), {1, .48F, .28F}, {1, .18F, .045F}, TEXT("태양이 직접 비추는 빛의 색을 조절합니다.")},
		{TEXT("Ambient"), TEXT("주변광"), {1, .62F, .48F}, {1, .36F, .16F}, TEXT("그늘을 포함해 하늘에서 퍼지는 주변 빛의 색을 조절합니다.")},
		{TEXT("Zenith"), TEXT("하늘 위쪽"), {.12F, .075F, .17F}, {.18F, .035F, .09F}, TEXT("머리 위쪽 하늘의 색을 조절합니다.")},
		{TEXT("Horizon"), TEXT("지평선"), {.9F, .32F, .18F}, {1, .22F, .045F}, TEXT("먼 지평선 부근 하늘의 색을 조절합니다.")},
		{TEXT("Cloud"), TEXT("구름"), {.9F, .45F, .4F}, {.95F, .22F, .08F}, TEXT("하늘에 보이는 구름의 색을 조절합니다.")},
		{TEXT("Fog"), TEXT("안개"), {.24F, .13F, .13F}, {.28F, .07F, .035F}, TEXT("먼 풍경에 겹쳐 보이는 안개의 색을 조절합니다.")},
		{TEXT("Presentation"), TEXT("카툰 색 보정"), {1.04F, .86F, .76F}, {1.1F, .64F, .4F}, TEXT("카툰 표현을 포함한 게임 화면에 더할 색감을 조절합니다.")}
	};
	return colors;
}

FName TODColorKey(FName const id, FName const phase)
{
	return FName(*(phase.ToString() + id.ToString()));
}

FName TODColorChannel(FName const key, TCHAR const channel)
{
	return FName(*(key.ToString() + FString::Chr(channel)));
}

void SetTODColor(TMap<FName, float>& values, FName const key, FLinearColor const& color, float const gain)
{
	values.Add(TODColorChannel(key, 'R'), color.R);
	values.Add(TODColorChannel(key, 'G'), color.G);
	values.Add(TODColorChannel(key, 'B'), color.B);
	values.Add(TODColorChannel(key, 'I'), gain);
}

FLinearColor GetTODColorBase(TMap<FName, float> const& values, FName const key)
{
	return {values.FindRef(TODColorChannel(key, 'R')), values.FindRef(TODColorChannel(key, 'G')), values.FindRef(TODColorChannel(key, 'B'))};
}

FLinearColor GetTODColor(TMap<FName, float> const& values, FName const id, FName const phase)
{
	auto const key = TODColorKey(id, phase);
	auto color = GetTODColorBase(values, key) * values.FindRef(TODColorChannel(key, 'I'));
	color.A = 1;
	return color;
}

bool UpgradeTODSettings(TMap<FName, float>& values, FString& error)
{
	auto const isFoam = [](FName const key)
    {
        auto const text = key.ToString();
        return text.StartsWith(TEXT("WaterFoam")) || text.StartsWith(TEXT("DawnFoam")) || text.StartsWith(TEXT("DuskFoam"));
    };
    if (values.Num() == 108)
    {
        auto upgraded = GetTODDefaults();
        for (auto const& entry : upgraded)
        {
            if (!isFoam(entry.Key) && !values.Contains(entry.Key))
            {
                error = TEXT("이전 TOD 설정 항목이 누락됐습니다.");
                return false;
            }
        }
        for (auto const& entry : values)
        {
            if (!upgraded.Contains(entry.Key) || isFoam(entry.Key))
            {
                error = TEXT("이전 TOD 설정 형식이 올바르지 않습니다.");
                return false;
            }
            upgraded[entry.Key] = entry.Value;
        }
        if (!ValidateTODSettings(upgraded,error))
        {
            return false;
        }
        values = MoveTemp(upgraded);
        return true;
    }
    // 이전 설정에는 수면 색상 기본값을 보충한다.
	if (values.Num() == GetTODSettings().Num() || values.Num() == 52 || values.Num() == 23 || values.Num() == 79 || values.Num() == 94 || values.Num() == 101 || values.Num() == 105)
	{
		if (values.Num() == 23 || values.Num() == 79 || values.Num() == 52)
        {
            for (auto const& setting : GetTODSettings())
            {
                if (!isFoam(setting._id) && (values.Num()==52 || setting._group != TEXT("날씨")) && !values.Contains(setting._id))
                {
                    error = TEXT("기존 TOD 항목이 누락됐습니다.");
                    return false;
                }
            }
            if (values.Num() == 79)
            {
                for (auto const& color : GetTODColors())
                {
                    if (color._id == TEXT("Foam"))
                    {
                        continue;
                    }
                    for (auto const phase : {FName(TEXT("Dawn")), FName(TEXT("Dusk"))})
                    {
                        for (TCHAR const channel : {TEXT('R'), TEXT('G'), TEXT('B'), TEXT('I')})
                        {
                            if (!values.Contains(TODColorChannel(TODColorKey(color._id, phase), channel)))
                            {
                                error = TEXT("기존 색상 항목이 누락됐습니다.");
                                return false;
                            }
                        }
                    }
                }
            }
        }
        if (values.Num()==94)
        {
            for (auto const& entry : GetTODDefaults())
            {
                if (!isFoam(entry.Key) && !entry.Key.ToString().StartsWith(TEXT("Water")) && !values.Contains(entry.Key))
                {
                    error = TEXT("이전 TOD·날씨 항목이 누락됐습니다.");
                    return false;
                }
            }
        }
        if (values.Num()==101)
        {
            for (auto const& entry : GetTODDefaults())
            {
                bool const added = isFoam(entry.Key) || entry.Key==TEXT("WaterFootStrength") || entry.Key==TEXT("WaterLandingStrength") || entry.Key==TEXT("WaterDepthEnabled") || entry.Key==TEXT("WaterDepthInfluence") || entry.Key==TEXT("WaterJumpStrength") || entry.Key==TEXT("WaterAttackStrength") || entry.Key==TEXT("WaterDodgeStrength");
                if (!added && !values.Contains(entry.Key))
                {
                    error = TEXT("이전 수면 설정 항목이 누락됐습니다.");
                    return false;
                }
            }
        }
        if (values.Num()==105)
        {
            for (auto const& entry : GetTODDefaults())
            {
                bool const added = isFoam(entry.Key) || entry.Key==TEXT("WaterJumpStrength") || entry.Key==TEXT("WaterAttackStrength") || entry.Key==TEXT("WaterDodgeStrength");
                if (!added && !values.Contains(entry.Key))
                {
                    error = TEXT("이전 수면 설정 항목이 누락됐습니다.");
                    return false;
                }
            }
        }
        auto upgraded = GetTODDefaults();
		for (auto const& entry : values)
		{
			if (!upgraded.Contains(entry.Key))
			{
				error = TEXT("지원하지 않는 TOD 항목이 있습니다.");
				return false;
			}
			upgraded[entry.Key] = entry.Value;
		}
		if (!ValidateTODSettings(upgraded, error))
		{
			return false;
		}
		values = MoveTemp(upgraded);
	}
	return ValidateTODSettings(values, error);
}
