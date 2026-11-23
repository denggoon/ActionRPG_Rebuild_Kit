#pragma once
#include "CoreMinimal.h"
#include "CombatHitTypes.h"
#include "CombatDamageRules.h"

// 적중 시점의 표적 방향과 공격자 위치로 피해를 계산한다.
class ACTIONRPG_API FCombatDamageLibrary
{
public:
	static FCombatHitResult Calculate(FCombatHitRequest const& request, FTransform const& target, TObjectPtr<UCombatDamageRules> const rules, bool const allowBonus);
};
