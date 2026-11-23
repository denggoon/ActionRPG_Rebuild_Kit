#pragma once

#include "CoreMinimal.h"

// 사용자 줌 거리와 분리한 자동 당김 비율만 적분한다.
struct FCameraAutomaticDistance
{
    void Reset()
    {
        _amount=0;
        _target=0;
        _velocity=0;
        _clearTime=0;
    }

    double Update(double const requested,double const wanted,double const minimum,float const deltaSeconds,float const approachSpeed,float const restoreSpeed)
    {
        auto const dt=FMath::Clamp(static_cast<double>(deltaSeconds),0.0,.25);
        auto const desired=FMath::Clamp(1-wanted/FMath::Max(1.0,requested),0.0,.35);
        auto const deadband=FMath::Max(.008,6.0/FMath::Max(1.0,requested));
        if (desired>_target+deadband)
        {
            _target=desired;
            _clearTime=0;
        }
        else if (desired<_target-deadband)
        {
            _clearTime+=dt;
            if (_clearTime>=.25)
            {
                _target=desired;
            }
        }
        else
        {
            _clearTime=0;
        }
        auto const duration=_target>_amount ? FMath::Clamp(10.5/FMath::Max(1.0,double(approachSpeed)),.18,2.0)
            : FMath::Clamp(4.0/FMath::Max(.1,double(restoreSpeed)),.35,3.0);
        auto const omega=4.74/duration;
        auto remaining=dt;
        while (remaining>UE_SMALL_NUMBER)
        {
            auto const step=FMath::Min(remaining,1.0/120);
            auto const acceleration=FMath::Clamp(omega*omega*(_target-_amount)-2*omega*_velocity,-2.8/(duration*duration),2.8/(duration*duration));
            _velocity=FMath::Clamp(_velocity+acceleration*step,-.7/duration,.7/duration);
            auto const next=FMath::Clamp(_amount+_velocity*step,0.0,1.0);
            if ((_amount-_target)*(next-_target)<=0)
            {
                _amount=_target;
                _velocity=0;
            }
            else
            {
                _amount=next;
            }
            remaining-=step;
        }
        if (FMath::Abs(_amount-_target)<.0001 && FMath::Abs(_velocity)<.001)
        {
            _amount=_target;
            _velocity=0;
        }
        return FMath::Clamp(requested*(1-_amount),FMath::Min(minimum,requested),requested);
    }

    void RebaseAfterSafety(double const requested,double const actual)
    {
        _amount=FMath::Clamp(1-actual/FMath::Max(1.0,requested),0.0,1.0);
        _velocity=0;
    }
    double GetAmount() const { return _amount; }
private:
    double _amount=0;
    double _target=0;
    double _velocity=0;
    double _clearTime=0;
};
