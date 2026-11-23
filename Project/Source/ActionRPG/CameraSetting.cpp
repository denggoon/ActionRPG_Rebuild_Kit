#include "CameraSetting.h"

namespace
{
	FString Description(FName const id)
	{
#define CAMERA_DESCRIPTION(key, text) \
		if (id == TEXT(#key)) \
		{ \
			return TEXT(text); \
		}
#include "CameraSettingDescriptions.inl"
#undef CAMERA_DESCRIPTION
		return FString();
	}
}

TArray<FCameraSetting> GetCameraSettings()
{
	return {
#define CAMERA_SETTING(id, label, group, minimum, maximum, step, value) {TEXT(#id), TEXT(label), TEXT(group), minimum, maximum, step, Description(TEXT(#id))},
#include "CameraSettings.inl"
#undef CAMERA_SETTING
	};
}

TArray<FString> GetCameraSettingChoices(FName const id)
{
	if (id == TEXT("DragYawLock") || id == TEXT("DragPitchLock"))
    {
        return {TEXT("끄기"),TEXT("켜기")};
    }
	if (id == TEXT("Projection"))
	{
		return {TEXT("원근 투영"), TEXT("직교 투영")};
	}
	if (id == TEXT("AutoAngle") || id == TEXT("OcclusionFade") || id == TEXT("OcclusionZone")
		|| id == TEXT("OcclusionSilhouette") || id == TEXT("OcclusionAvoid") || id == TEXT("RecoveryHighView"))
	{
		return {TEXT("끄기"), TEXT("켜기")};
	}
	if (id == TEXT("OcclusionDisplay"))
    {
        return {TEXT("끄기"), TEXT("전체 페이드"), TEXT("주변 디더링"), TEXT("주변 컷아웃"), TEXT("실루엣")};
    }
    if (id == TEXT("OcclusionMode"))
	{
		return {TEXT("대상 구조물 전체 페이드"), TEXT("PC 주변만 걷어내기"), TEXT("PC 주변 컷아웃")};
	}
	if (id == TEXT("RecoveryPolicy"))
	{
		return {TEXT("구도 유지 우선 · 권장"), TEXT("장애물 앞 거리 제한 우선")};
	}
	if (id == TEXT("RecoveryFadeTrigger"))
	{
		return {TEXT("가림이 발생하면 사용"), TEXT("충돌 보정 최소 거리에 도달하면 사용")};
	}
	if (id == TEXT("AngleMode"))
	{
		return {TEXT("목표 각도"), TEXT("기준 대비 변화량")};
	}
	if (id == TEXT("AngleCurve"))
	{
		return {TEXT("일정하게"), TEXT("부드럽게"), TEXT("초반 빠르게"), TEXT("후반 빠르게")};
	}
	if (id == TEXT("ManualPolicy"))
	{
		return {TEXT("자동 보정 중단"), TEXT("수동값을 기준에 반영")};
	}
	if (id == TEXT("ReturnPolicy"))
	{
		return {TEXT("이전 수동 시점으로"), TEXT("현재 시선 유지")};
	}
	if (id == TEXT("CollisionEnabled"))
	{
		return {TEXT("끄기"), TEXT("켜기")};
	}
	if (id == TEXT("InvertY"))
	{
		return {TEXT("끄기"), TEXT("켜기")};
	}
	return {};
}

TMap<FName, float> GetLegacyCameraExtensions()
{
	return {{TEXT("DragYawLock"),0},{TEXT("DragPitchLock"),0},
#define CAMERA_REVIEW_SETTING(id, label, group, minimum, maximum, step, value, initial) {TEXT(#id), initial},
#include "CameraReviewSettings.inl"
#undef CAMERA_REVIEW_SETTING
	};
}
