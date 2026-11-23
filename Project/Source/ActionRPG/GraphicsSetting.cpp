#include "GraphicsSetting.h"

TArray<FGraphicsSetting> const& GetGraphicsSettings()
{
	static TArray<FGraphicsSetting> const settings = {
#define GRAPHICS_SETTING(id, label, description, page, low, high, step, value, character) {TEXT(#id), TEXT(label), TEXT(description), page, low, high, step, value, character},
#include "GraphicsSettings.inl"
#undef GRAPHICS_SETTING
	};
	return settings;
}

FString GetGraphicsStyleName(int32 const style)
{
	static TArray<FString> const names = {TEXT("원본 · 레벨 기본"), TEXT("젤다풍"), TEXT("마비노기 모바일풍"), TEXT("트오세풍")};
	return names.IsValidIndex(style) ? names[style] : TEXT("알 수 없는 스타일");
}

TArray<FString> GetGraphicsChoices(FName const id)
{
	if (id == TEXT("PcMode") || id == TEXT("SurfaceMode"))
	{
		return {TEXT("원본 재질"), TEXT("두 면 음영"), TEXT("부드러운 면 음영"), TEXT("단계 음영과 안료")};
	}
	return {};
}
