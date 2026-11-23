#pragma once
#include "CoreMinimal.h"

// 손가락 뼈가 없는 PC의 쥐는 손 모프와 손잡이가 공유하는 기준이다.
namespace WeaponGripCalibration
{
	inline FVector const RightPalmLocal(2.6, 0, 13);
	inline FVector const LeftPalmLocal(-2.6, 0, 12);
	inline constexpr float RightHandleHeight = -5;
	inline constexpr float HandSpacing = 11;
	inline FName const MorphName(TEXT("GuardHandGrip"));
}
