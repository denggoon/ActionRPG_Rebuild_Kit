#include "CombatDamageLibrary.h"

FCombatHitResult FCombatDamageLibrary::Calculate(FCombatHitRequest const& request, FTransform const& target, TObjectPtr<UCombatDamageRules> const rules, bool const allowBonus)
{
	FCombatHitResult result;
	result._baseDamage = request._baseDamage;
	result._calculatedDamage = request._baseDamage;
	result._point = request._point;
	result._direction = request._direction;
	result._attackSerial = request._attackSerial;
	result._source = request._source;
	if (!allowBonus || !IsValid(rules) || (request._source == ECombatHitSource::DirectBlade ? !rules->_directBladeBonus : !rules->_groundImpactBonus))
	{
		return result;
	}
	result._position = ECombatHitPosition::Front;
	auto const offset = request._attackerPosition - target.GetLocation();
	if (offset.ContainsNaN() || offset.SizeSquared2D() < 1.0)
	{
		return result;
	}
	auto const forward = target.GetUnitAxis(EAxis::X).GetSafeNormal2D();
	if (forward.IsNearlyZero())
	{
		return result;
	}
	auto const frontAngle = FMath::Clamp(FMath::IsFinite(rules->_frontHalfAngle) ? rules->_frontHalfAngle : 60.0F, 0.0F, 179.0F);
	auto const rearAngle = FMath::Clamp(FMath::IsFinite(rules->_rearStartAngle) ? rules->_rearStartAngle : 135.0F, frontAngle + 0.01F, 180.0F);
	auto const dot = FVector::DotProduct(forward, offset.GetSafeNormal2D());
	constexpr double boundaryTolerance = 0.000001;
	if (dot >= FMath::Cos(FMath::DegreesToRadians(frontAngle)) - boundaryTolerance)
	{
		return result;
	}
	if (dot <= FMath::Cos(FMath::DegreesToRadians(rearAngle)) + boundaryTolerance)
	{
		result._position = ECombatHitPosition::Rear;
		result._multiplier = rules->_rearMultiplier;
	}
	else
	{
		result._position = ECombatHitPosition::Side;
		result._multiplier = rules->_sideMultiplier;
	}
	result._multiplier = FMath::IsFinite(result._multiplier) ? FMath::Max(result._multiplier, 1.0F) : 1.0F;
	result._calculatedDamage = result._baseDamage * result._multiplier;
	return result;
}
