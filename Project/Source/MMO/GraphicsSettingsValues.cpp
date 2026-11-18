#include "GraphicsSettingsComponent.h"
#include "GraphicsSetting.h"
#include "GraphicsSettingsParameters.h"
#include "TestLevelCharacter.h"
#include "Materials/MaterialInterface.h"

void UGraphicsSettingsComponent::ExpandDefaultValues(int32 const style, TMap<FName, float>& values) const
{
	auto const& original = _character->_originalCameraPostProcessSettings;
	auto const color = [](FVector4 const& vector) { return FLinearColor(vector.X, vector.Y, vector.Z); };
	TArray<float> const saturation = {static_cast<float>(original.ColorSaturation.X), 1.07F, 1.04F, .98F};
	TArray<float> const contrast = {static_cast<float>(original.ColorContrast.X), 1.07F, .87F, .97F};
	TArray<FLinearColor> const gain = {color(original.ColorGain), FLinearColor(1.04F, 1.02F, .96F), FLinearColor(1.06F, 1.05F, 1.02F), FLinearColor(1.03F, 1.01F, .97F)};
	TArray<FLinearColor> const grass = {_character->_mainSetOriginalGrassTint, FLinearColor(.96F, 1.02F, .88F), FLinearColor(.95F, 1.01F, .91F), FLinearColor::White};
	TArray<FLinearColor> const dirt = {_character->_mainSetOriginalDirtTint, FLinearColor(.88F, .75F, .68F), FLinearColor(.95F, .83F, .69F), FLinearColor::White};
	values[TEXT("ColorCorrection")] = style != 0 ? 1 : 0;
	values[TEXT("Saturation")] = saturation[style];
	values[TEXT("Contrast")] = contrast[style];
	GraphicsParameters::StoreColor(values, TEXT("Gain"), gain[style]);
	GraphicsParameters::StoreColor(values, TEXT("Shadow"), style == 3 ? FLinearColor(.87F, 1, 1.10F) : color(original.ColorGainShadows));
	GraphicsParameters::StoreColor(values, TEXT("Highlight"), style == 3 ? FLinearColor(1.10F, 1.04F, .88F) : color(original.ColorGainHighlights));
	GraphicsParameters::StoreColor(values, TEXT("Grass"), grass[style]);
	GraphicsParameters::StoreColor(values, TEXT("Dirt"), dirt[style]);
	TArray<TObjectPtr<UMaterialInterface>> const backgrounds = {_character->_mainSetOriginalToon, _character->_mainSetZeldaToon, _character->_mainSetMabinogiToon, _character->_mainSetTreeOfSaviorToon};
	auto const background = backgrounds[style];
	if (IsValid(background))
	{
		for (auto const& pair : GraphicsParameters::BackgroundScalars())
		{
			background->GetScalarParameterValue(FHashedMaterialParameterInfo(pair.Value), values[pair.Key]);
		}
		for (auto const& pair : GraphicsParameters::BackgroundColors())
		{
			FLinearColor tint;
			if (background->GetVectorParameterValue(FHashedMaterialParameterInfo(pair.Value), tint))
			{
				GraphicsParameters::StoreColor(values, pair.Key, tint);
			}
		}
	}
	auto const prefix = style <= 1 ? TEXT("MI_Cel_") : style == 2 ? TEXT("MI_Mabinogi_Cel_") : TEXT("MI_TreeOfSavior_Cel_");
	TObjectPtr<UMaterialInterface> const pc = LoadObject<UMaterialInterface>(nullptr, *(FString(TEXT("/Game/Ported/TestLevel/StylizedLook/")) + prefix + TEXT("M_SeoyoonSurface")));
	if (IsValid(pc))
	{
		for (auto const& pair : GraphicsParameters::CharacterColors())
		{
			FLinearColor tint;
			if (pc->GetVectorParameterValue(FHashedMaterialParameterInfo(pair.Value), tint))
			{
				GraphicsParameters::StoreColor(values, pair.Key, tint);
			}
		}
	}
}

bool UGraphicsSettingsComponent::UpgradeValues(FGraphicsStyleValues& settings, int32 const version, int32 const style, FString& error) const
{
	if (version >= 3)
	{
		return true;
	}
	auto const previous = settings._values;
	TArray<FName> const legacyIds = {TEXT("Brightness"), TEXT("Contrast"), TEXT("Saturation"), TEXT("Temperature"), TEXT("Tint"), TEXT("Shadows"), TEXT("Highlights"), TEXT("ToonIntensity"), TEXT("CharacterBrightness"), TEXT("CharacterSaturation"), TEXT("Threshold"), TEXT("Softness"), TEXT("RimStrength"), TEXT("RimPower"), TEXT("Bloom"), TEXT("Grain"), TEXT("Sharpness"), TEXT("Vignette"), TEXT("Watercolor"), TEXT("ColorProfile"), TEXT("TerrainPalette"), TEXT("BackgroundMode"), TEXT("PcMode"), TEXT("SurfaceMode"), TEXT("Foliage")};
	if (previous.Num() != legacyIds.Num() || legacyIds.ContainsByPredicate([&](FName const id) { return !previous.Contains(id); }))
	{
		error = TEXT("이전 버전의 그래픽 설정 항목 개수가 올바르지 않습니다.");
		return false;
	}
	for (auto const& pair : previous)
	{
		auto const special = pair.Key == TEXT("ColorProfile") || pair.Key == TEXT("TerrainPalette") || pair.Key == TEXT("BackgroundMode");
		auto const index = GetGraphicsSettings().IndexOfByPredicate([&](auto const& setting) { return setting._id == pair.Key; });
		if (!FMath::IsFinite(pair.Value) || (!special && index == INDEX_NONE))
		{
			error = TEXT("이전 버전에 지원하지 않는 설정이 있습니다.");
			return false;
		}
		auto const minimum = special ? 0 : GetGraphicsSettings()[index]._minimum;
		auto const maximum = special ? (pair.Key == TEXT("BackgroundMode") ? 4 : 3) : GetGraphicsSettings()[index]._maximum;
		if (pair.Value < minimum || pair.Value > maximum || ((special || GetGraphicsSettings()[index]._step == 1) && pair.Value != FMath::RoundToFloat(pair.Value)))
		{
			error = TEXT("이전 버전의 그래픽 설정값이 허용 범위를 벗어났습니다.");
			return false;
		}
	}
	for (auto const id : {TEXT("ColorProfile"), TEXT("TerrainPalette"), TEXT("BackgroundMode"), TEXT("PcMode")})
	{
		if (!previous.Contains(id))
		{
			error = TEXT("이전 버전의 표현 방식이 누락되었습니다.");
			return false;
		}
	}
	auto const palette = static_cast<int32>(previous[TEXT("ColorProfile")]);
	auto const terrain = static_cast<int32>(previous[TEXT("TerrainPalette")]);
	auto const background = static_cast<int32>(previous[TEXT("BackgroundMode")]);
	auto const pc = static_cast<int32>(previous[TEXT("PcMode")]);
	auto values = _defaults._styles[0]._values;
	for (auto const& pair : previous)
	{
		if (values.Contains(pair.Key))
		{
			values[pair.Key] = pair.Value;
		}
	}
	auto const copyColor = [&](FName const prefix, int32 const index)
	{
		GraphicsParameters::StoreColor(values, prefix, GraphicsParameters::ReadColor(_defaults._styles[index]._values, prefix));
	};
	for (auto const prefix : {TEXT("Gain"), TEXT("Shadow"), TEXT("Highlight")})
	{
		copyColor(prefix, palette);
	}
	copyColor(TEXT("Grass"), terrain);
	copyColor(TEXT("Dirt"), terrain);
	for (auto const& pair : GraphicsParameters::CharacterColors())
	{
		copyColor(pair.Key, pc);
	}
	for (auto const& pair : GraphicsParameters::BackgroundScalars())
	{
		if (pair.Key != TEXT("ToonIntensity"))
		{
			values[pair.Key] = _defaults._styles[background == 4 ? 0 : background]._values[pair.Key];
		}
	}
	for (auto const& pair : GraphicsParameters::BackgroundColors())
	{
		copyColor(pair.Key, background == 4 ? 0 : background);
	}
	values[TEXT("Saturation")] *= _defaults._styles[palette]._values[TEXT("Saturation")];
	values[TEXT("Contrast")] *= _defaults._styles[palette]._values[TEXT("Contrast")];
	values[TEXT("BackgroundEnabled")] = background == 4 ? 0 : 1;
	values[TEXT("ColorCorrection")] = palette != 0 || previous.FindRef(TEXT("Brightness")) != 1 || previous.FindRef(TEXT("Contrast")) != 1 || previous.FindRef(TEXT("Saturation")) != 1 || previous.FindRef(TEXT("Shadows")) != 1 || previous.FindRef(TEXT("Highlights")) != 1 || previous.FindRef(TEXT("Temperature")) != 0 || previous.FindRef(TEXT("Tint")) != 0 ? 1 : 0;
	settings._values = MoveTemp(values);
	return true;
}
