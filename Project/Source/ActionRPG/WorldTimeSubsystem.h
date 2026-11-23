#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "WorldTimeSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FWorldNightChanged, bool);

// 게임 인스턴스가 시간을 보관하므로 레벨 이동 중에도 같은 시각을 이어간다.
UCLASS()
class ACTIONRPG_API UWorldTimeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	void InitializeClock(double const hour, double const dayMinutes, double const rate);
	void Advance(double const seconds);
	void Configure(double const dayMinutes, double const rate);
	void SetHour(double const hour);
	void SetPaused(bool const paused);
	double GetHour() const;
	int64 GetDay() const;
	double GetAbsoluteHours() const;
	bool IsPaused() const { return _paused; }
	bool IsInitialized() const { return _initialized; }
	bool IsNight() const { return GetHour() >= 20 || GetHour() < 4; }
	FWorldNightChanged _nightChanged;
private:
	void Rebase();
	double _elapsed = 0;
	double _anchorSeconds = 0;
	double _anchorHours = 14;
	double _dayMinutes = 30;
	double _rate = 1;
	bool _paused = false;
	bool _initialized = false;
};
