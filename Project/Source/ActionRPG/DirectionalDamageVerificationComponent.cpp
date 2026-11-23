#include "DirectionalDamageVerificationComponent.h"
#include "CombatDamageLibrary.h"
#include "CombatHealthComponent.h"
#include "CharacterCombatComponent.h"
#include "CharacterAttackSet.h"
#include "TestLevelCharacter.h"
#include "TrainingDummyActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void UDirectionalDamageVerificationComponent::Initialize(ATestLevelCharacter& character)
{
	_character = &character;
	_combat = character.FindComponentByClass<UCharacterCombatComponent>();
	_rules = _combat->_attackSet->_damageRules;
	_origin = character.GetActorLocation();
	for (TActorIterator<ATrainingDummyActor> iterator(GetWorld()); iterator; ++iterator)
	{
		_origin = iterator->GetActorLocation() + FVector(-500, 0, 0);
		break;
	}
	_start = GetWorld()->GetTimeSeconds();
	FTimerManagerTimerParameters parameters;
	parameters.bLoop = true;
	parameters.bMaxOncePerFrame = true;
	GetWorld()->GetTimerManager().SetTimer(_timer, this, &UDirectionalDamageVerificationComponent::Update, 1.0F / 120.0F, parameters);
}

void UDirectionalDamageVerificationComponent::CheckRules()
{
	if (!IsValid(_rules))
	{
		_passed = false;
		UE_LOG(LogTemp, Error, TEXT("방향 피해 규칙이 연결되지 않았습니다"));
		return;
	}
	struct FCase
	{
		float _angle;
		ECombatHitPosition _position;
		float _damage;
	};
	TArray<FCase> const cases = {
		{-180, ECombatHitPosition::Rear, 130}, {-135, ECombatHitPosition::Rear, 130},
		{-134.99F, ECombatHitPosition::Side, 115}, {-90, ECombatHitPosition::Side, 115},
		{-60, ECombatHitPosition::Front, 100}, {0, ECombatHitPosition::Front, 100},
		{59.99F, ECombatHitPosition::Front, 100}, {60, ECombatHitPosition::Front, 100},
		{60.01F, ECombatHitPosition::Side, 115}, {134.99F, ECombatHitPosition::Side, 115},
		{135, ECombatHitPosition::Rear, 130}, {180, ECombatHitPosition::Rear, 130}};
	auto const recordRuleResult = [&](bool const condition)
	{
		++_ruleChecks;
		_passed &= condition;
		if (!condition)
		{
			UE_LOG(LogTemp, Error, TEXT("방향 피해 규칙 검사 %d 실패"), _ruleChecks);
		}
	};
	for (auto const yaw : {0.0F, 77.0F})
	{
		FTransform const target(FRotator(0, yaw, 0), FVector(100, 200, 30));
		for (auto const& entry : cases)
		{
			FCombatHitRequest request;
			request._baseDamage = 100;
			request._attackerPosition = target.GetLocation() + FRotator(0, yaw + entry._angle, 0).Vector() * 150 + FVector(0, 0, 1000);
			auto const hit = FCombatDamageLibrary::Calculate(request, target, _rules, true);
			recordRuleResult(hit._position == entry._position && FMath::IsNearlyEqual(hit._calculatedDamage, entry._damage, 0.01F));
			request._baseDamage = 220;
			request._source = ECombatHitSource::GroundImpact;
			auto const impact = FCombatDamageLibrary::Calculate(request, target, _rules, true);
			recordRuleResult(impact._position == ECombatHitPosition::None && impact._calculatedDamage == 220);
		}
	}
	FCombatHitRequest request;
	request._baseDamage = 100;
	request._attackerPosition = FVector::ZeroVector;
	recordRuleResult(FCombatDamageLibrary::Calculate(request, FTransform::Identity, _rules, true)._calculatedDamage == 100);
	request._attackerPosition = FVector(-100, 0, 1000);
	recordRuleResult(FCombatDamageLibrary::Calculate(request, FTransform::Identity, _rules, true)._position == ECombatHitPosition::Rear);
	recordRuleResult(FCombatDamageLibrary::Calculate(request, FTransform::Identity, _rules, false)._calculatedDamage == 100);
	recordRuleResult(FCombatDamageLibrary::Calculate(request, FTransform::Identity, {}, true)._calculatedDamage == 100);
	request._baseDamage = 220;
	recordRuleResult(FMath::IsNearlyEqual(FCombatDamageLibrary::Calculate(request, FTransform::Identity, _rules, true)._calculatedDamage, 286.0F, 0.01F));
	request._baseDamage = 100;
	request._attackerPosition = _origin - FVector(100, 0, 0);
	_health->_maximumHealth = 50;
	_health->_autoRestore = false;
	_health->Restore();
	recordRuleResult(_health->ReceiveCombatHit(request, _rules));
	recordRuleResult(_health->GetHealth() == 0 && _health->GetTotalDamage() == 50 && _health->GetLastHit()._appliedDamage == 50);
	recordRuleResult(!_health->ReceiveCombatHit(request, _rules));
	_health->_maximumHealth = 1000;
	_health->Restore();
	recordRuleResult(_health->ReceiveHit(100, _origin, FVector::ForwardVector) && _health->GetTotalDamage() == 100);
	_health->Restore();
	_health->_allowDirectionalBonus = false;
	recordRuleResult(_health->ReceiveCombatHit(request, _rules) && _health->GetTotalDamage() == 100);
	_health->_allowDirectionalBonus = true;
	_health->Restore();
}

void UDirectionalDamageVerificationComponent::BeginScenario()
{
	_combat->SetAttackHeld(false);
	_combat->CancelAttack();
	_character->SetVirtualMovementInput(FVector2D::ZeroVector);
	_character->GetCharacterMovement()->StopMovementImmediately();
	auto const yaw = _scenario == 4 ? 77.0F : 0.0F;
	_target->SetActorRotation(FRotator(0, yaw, 0));
	UE_LOG(LogTemp, Display, TEXT("방향 검사 배치: 표적=%s 위치=%s 크기=%s 규칙=%s 허용=%d"),
		*_target->GetName(), *_target->GetActorLocation().ToString(), *_target->GetActorScale3D().ToString(),
		*GetNameSafe(_rules), _health->_allowDirectionalBonus);
	_health->_maximumHealth = 1000;
	_health->Restore();
	float const angle = _scenario == 1 ? 90.0F : (_scenario == 2 ? -90.0F : ((_scenario == 3 || _scenario == 4 || _scenario == 6) ? 180.0F : 0.0F));
	auto const position = _origin + FRotator(0, yaw + angle, 0).Vector() * 150 + FVector(0, 0, _character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2);
	_character->SetActorLocation(position, false, nullptr, ETeleportType::TeleportPhysics);
	_character->SetActorRotation(FRotator(0, (_origin - position).Rotation().Yaw, 0));
	_character->SetCameraStateForVerification(0.65F, _scenario == 4 ? 135.0F : 0.0F, 25);
	_pressed = false;
	_airRequested = false;
	_start = GetWorld()->GetTimeSeconds();
}

void UDirectionalDamageVerificationComponent::Update()
{
	if (_scenario < 0)
	{
		if (GetWorld()->GetTimeSeconds() - _start < 2)
		{
			return;
		}
		_target = GetWorld()->SpawnActor<ATrainingDummyActor>(_origin, FRotator::ZeroRotator);
		// 장식용 배경의 충돌면 대신 플레이어가 밟을 수 있는 바닥에 검사 표적을 놓는다.
		FCollisionQueryParams query;
		query.AddIgnoredActor(_target);
		query.AddIgnoredActor(_character.Get());
		FHitResult floor;
		if (GetWorld()->LineTraceSingleByChannel(floor, _origin + FVector(0, 0, 600), _origin - FVector(0, 0, 1000), ECC_Pawn, query) && !floor.bStartPenetrating)
		{
			_target->SetActorLocation(floor.ImpactPoint + FVector(0, 0, 1));
		}
		_target->SetActorScale3D(FVector::OneVector);
		_origin = _target->GetActorLocation();
		_health = _target->FindComponentByClass<UCombatHealthComponent>();
		CheckRules();
		_scenario = 0;
		UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(), TEXT("t.MaxFPS 60"));
		BeginScenario();
	}
	auto const time = GetWorld()->GetTimeSeconds() - _start;
	if (!_pressed && time > 0.25F)
	{
		_pressed = true;
		if (_scenario == 6)
		{
			_character->RequestJump();
		}
		else
		{
			_character->RequestAttack();
		}
	}
	if (_scenario == 5 && time > 0.32F)
	{
		_target->SetActorRotation(FRotator(0, 180, 0));
	}
	if (_scenario == 6 && time > 0.45F && !_airRequested)
	{
		_airRequested = _character->RequestAttack();
		_character->StopJumping();
	}
	if ((_scenario == 0 || _scenario == 1 || _scenario == 3) && time > 0.95F && time < 1.05F)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Screenshots/Directional%d.png"), _scenario), true, false);
	}
	if (time > 2.5F)
	{
		FinishScenario();
		++_scenario;
		if (_scenario < 7)
		{
			BeginScenario();
		}
		else
		{
			GetWorld()->GetTimerManager().ClearTimer(_timer);
			_combat->CancelAttack();
			_target->Destroy();
			UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(), TEXT("t.MaxFPS 0"));
			auto const report = FString::Printf(TEXT("{\"passed\":%s,\"rule_checks\":%d,\"scenarios\":[%s]}"), _passed ? TEXT("true") : TEXT("false"), _ruleChecks, *FString::Join(_reports, TEXT(",")));
			FFileHelper::SaveStringToFile(report, *(FPaths::ProjectSavedDir() / TEXT("DirectionalDamageVerification.json")));
			UE_LOG(LogTemp, Display, TEXT("DIRECTIONAL_DAMAGE_CHECK %s"), _passed ? TEXT("PASS") : TEXT("FAIL"));
			UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(), TEXT("quit"));
		}
	}
}

void UDirectionalDamageVerificationComponent::FinishScenario()
{
	auto const hit = _health->GetLastHit();
	auto const expected = _scenario == 0 ? ECombatHitPosition::Front : ((_scenario == 1 || _scenario == 2) ? ECombatHitPosition::Side : ECombatHitPosition::Rear);
	auto const damage = _scenario == 0 ? 100.0F : ((_scenario == 1 || _scenario == 2) ? 115.0F : 130.0F);
	auto passed = _health->GetHitCount() == 1;
	if (_scenario == 6)
	{
		passed &= _airRequested && hit._baseDamage == 220;
		passed &= hit._source == ECombatHitSource::GroundImpact ?
			(hit._position == ECombatHitPosition::None && hit._appliedDamage == 220) :
			(hit._position == ECombatHitPosition::Rear && FMath::IsNearlyEqual(hit._appliedDamage, 286.0F, 0.01F));
	}
	else
	{
		passed &= hit._position == expected && FMath::IsNearlyEqual(hit._appliedDamage, damage, 0.01F);
	}
	_passed &= passed;
	_reports.Add(FString::Printf(TEXT("{\"scenario\":%d,\"hits\":%d,\"position\":%d,\"damage\":%.1f,\"passed\":%s}"), _scenario, _health->GetHitCount(), static_cast<int32>(hit._position), hit._appliedDamage, passed ? TEXT("true") : TEXT("false")));
	UE_LOG(LogTemp, Display, TEXT("방향 피해 검사 %d: 구분=%d 피해=%.1f 결과=%s"), _scenario, static_cast<int32>(hit._position), hit._appliedDamage, passed ? TEXT("통과") : TEXT("실패"));
}
