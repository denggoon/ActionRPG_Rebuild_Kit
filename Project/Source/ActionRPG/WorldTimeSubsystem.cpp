#include "WorldTimeSubsystem.h"

void UWorldTimeSubsystem::InitializeClock(double const hour, double const dayMinutes, double const rate)
{
	if (!_initialized)
	{
		_initialized = true;
		_anchorHours = FMath::Clamp(hour, 0.0, 23.999);
		Configure(dayMinutes, rate);
	}
}

double UWorldTimeSubsystem::GetAbsoluteHours() const
{
	return _anchorHours + (_paused ? 0 : (_elapsed - _anchorSeconds) * 24.0 / (_dayMinutes * 60.0) * _rate);
}

double UWorldTimeSubsystem::GetHour() const
{
	return FMath::Fmod(GetAbsoluteHours(), 24.0);
}

int64 UWorldTimeSubsystem::GetDay() const
{
	return static_cast<int64>(FMath::FloorToDouble(GetAbsoluteHours() / 24.0)) + 1;
}

void UWorldTimeSubsystem::Rebase()
{
	_anchorHours = GetAbsoluteHours();
	_anchorSeconds = _elapsed;
}

void UWorldTimeSubsystem::Advance(double const seconds)
{
	if (FMath::IsFinite(seconds) && seconds > 0 && _initialized)
	{
		auto const before = IsNight();
		_elapsed += seconds;
		if (before != IsNight())
		{
			_nightChanged.Broadcast(IsNight());
		}
	}
}

void UWorldTimeSubsystem::Configure(double const dayMinutes, double const rate)
{
	if (!FMath::IsFinite(dayMinutes) || !FMath::IsFinite(rate))
	{
		return;
	}
	Rebase();
	_dayMinutes = FMath::Clamp(dayMinutes, 1.0, 1440.0);
	_rate = FMath::Clamp(rate, 0.1, 120.0);
}

void UWorldTimeSubsystem::SetHour(double const hour)
{
	if (FMath::IsFinite(hour))
	{
		// 기획 미리보기는 날짜와 게임 규칙 이벤트를 건드리지 않는다.
		Rebase();
		_anchorHours = (GetDay() - 1) * 24.0 + FMath::Fmod(FMath::Fmod(hour, 24.0) + 24.0, 24.0);
	}
}

void UWorldTimeSubsystem::SetPaused(bool const paused)
{
	Rebase();
	_paused = paused;
}
