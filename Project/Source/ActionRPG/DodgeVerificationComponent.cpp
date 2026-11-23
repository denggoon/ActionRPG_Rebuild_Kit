#include "DodgeVerificationComponent.h"
#include "TestLevelCharacter.h"
#include "CharacterDodgeComponent.h"
#include "CharacterCombatComponent.h"
#include "CombatHealthComponent.h"
#include "TrainingDummyActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void UDodgeVerificationComponent::Initialize(ATestLevelCharacter& character)
{
	_character = &character;
	_dodge = character.FindComponentByClass<UCharacterDodgeComponent>();
	_combat = character.FindComponentByClass<UCharacterCombatComponent>();
	_health = character.FindComponentByClass<UCombatHealthComponent>();
	_origin = character.GetActorLocation();
	for (TActorIterator<ATrainingDummyActor> iterator(GetWorld()); iterator; ++iterator)
	{
		_origin = iterator->GetActorLocation() + FVector(0, -700, 0);
		break;
	}
	FHitResult floor;
	if (GetWorld()->LineTraceSingleByObjectType(floor, _origin + FVector(0, 0, 600), _origin - FVector(0, 0, 1000), FCollisionObjectQueryParams(ECC_WorldStatic)))
	{
		_origin = floor.ImpactPoint + FVector(0, 0, character.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2);
	}
	_start = GetWorld()->GetTimeSeconds();
	FTimerManagerTimerParameters parameters;
	parameters.bLoop = true;
	parameters.bMaxOncePerFrame = true;
	GetWorld()->GetTimerManager().SetTimer(_timer, this, &UDodgeVerificationComponent::Update, 1.0F / 120.0F, parameters);
}

void UDodgeVerificationComponent::BeginScenario()
{
	for (auto const key : {TEXT("LeftShift"), TEXT("ThumbMouseButton"), TEXT("LeftMouseButton")})
	{
		_character->InjectInputForVerification(key, false, 0);
	}
	_combat->SetAttackHeld(false);
	_combat->CancelAttack();
	_character->SetVirtualMovementInput(FVector2D::ZeroVector);
	_character->GetCharacterMovement()->StopMovementImmediately();
	_character->SetActorLocation(_origin, false, nullptr, ETeleportType::TeleportPhysics);
	_character->SetActorRotation(FRotator::ZeroRotator);
	_health->Restore();
	_character->SetCameraStateForVerification(0.65F, 0, 25);
	_rollCount = 0;
	_pressed = false;
	_wasRolling = false;
	_immune = true;
	_damageRestored = false;
	_attackCancelled = false;
	_rollStart = _origin;
	_rollEnd = _origin;
	_recoverySampled = false;
	_runningRecoverySeen = false;
	_finishedRollDuration = 0;
	_start = GetWorld()->GetTimeSeconds();
	UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(), _scenario == 6 ? TEXT("t.MaxFPS 30") : TEXT("t.MaxFPS 60"));
	if (_scenario == 4)
	{
		TObjectPtr<AStaticMeshActor> const wall = GetWorld()->SpawnActor<AStaticMeshActor>(_origin + FVector(150, 0, 70), FRotator::ZeroRotator);
		wall->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		wall->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		wall->SetActorScale3D(FVector(0.2, 4, 3));
		wall->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		_wall = wall;
	}
}

void UDodgeVerificationComponent::Update()
{
	if (!_character.IsValid())
	{
		GetWorld()->GetTimerManager().ClearTimer(_timer);
		return;
	}
	if (_scenario < 0)
	{
		if (GetWorld()->GetTimeSeconds() - _start < 2)
		{
			return;
		}
		_scenario = 0;
		BeginScenario();
	}
	auto const time = GetWorld()->GetTimeSeconds() - _start;
	if (!_pressed && time > 0.25F)
	{
		_pressed = true;
		if (_scenario == 2 || _scenario == 7)
		{
			_character->RequestAttack();
			_character->RequestAttack();
		}
		else if (_scenario == 3)
		{
			_character->RequestJump();
		}
		else
		{
			if (_scenario == 1 || _scenario == 9)
			{
				_character->SetVirtualMovementInput(FVector2D(0, 1));
			}
			_character->InjectInputForVerification(_scenario == 1 ? TEXT("ThumbMouseButton") : TEXT("LeftShift"), true, 1);
		}
	}
	if (_scenario == 2 && time > 0.5F && !_attackCancelled)
	{
		_character->RequestAttack();
		_attackCancelled = _character->RequestDodge(FVector(0, -1, 0), true) && !_combat->IsAttacking();
	}
	if (_scenario == 7 && time > 0.45F && !_attackCancelled)
	{
		if (_combat->GetAttackStage() >= 2)
		{
			_attackCancelled = _character->RequestDodge(FVector(0, -1, 0), true) && !_combat->IsAttacking();
		}
		else
		{
			_character->RequestAttack();
		}
	}
	if (_scenario == 3 && time > 0.45F && time < 0.75F)
	{
		_immune &= !_character->RequestDodge(FVector::ForwardVector, true);
	}
	auto const rolling = _dodge->IsDodging();
	if (rolling && !_wasRolling)
	{
		++_rollCount;
		_rollStart = _character->GetActorLocation();
		_rollTime = time;
	}
	if (rolling)
	{
		if (_scenario == 8 && time - _rollTime > 0.68F)
		{
			_character->SetVirtualMovementInput(FVector2D(1, 0));
		}
		if (_scenario == 9 && time - _rollTime > 0.65F)
		{
			_character->SetVirtualMovementInput(FVector2D::ZeroVector);
		}
		if (_dodge->IsRunningRecovery() && !_runningRecoverySeen)
		{
			_runningRecoverySeen = true;
			_runningStart = _character->GetActorLocation();
		}
		if (!_recoverySampled && time - _rollTime >= 0.60F)
		{
			_recoveryPosition = _character->GetActorLocation();
			_recoverySampled = true;
		}
		_immune &= _health->IsInvulnerable() && !_health->ReceiveHit(1, _origin, FVector::ForwardVector);
		_immune &= !_character->RequestAttack();
		if (time - _rollTime > 0.42F && time - _rollTime < 0.46F && _scenario <= 1)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Screenshots/Dodge%d.png"), _scenario), true, false);
		}
	}
	if (!rolling && _wasRolling)
	{
		_rollEnd = _character->GetActorLocation();
		_finishedRollDuration = time - _rollTime;
		_damageRestored = !_health->IsInvulnerable() && _health->ReceiveHit(1, _origin, FVector::ForwardVector);
		_character->SetVirtualMovementInput(FVector2D::ZeroVector);
	}
	_wasRolling = rolling;
	if (time > 1.7F && _scenario != 5)
	{
		_character->InjectInputForVerification(TEXT("LeftShift"), false, 0);
		_character->InjectInputForVerification(TEXT("ThumbMouseButton"), false, 0);
	}
	if (time > 3)
	{
		FinishScenario();
		++_scenario;
		if (_scenario < 10)
		{
			BeginScenario();
		}
		else
		{
			GetWorld()->GetTimerManager().ClearTimer(_timer);
			_character->InjectInputForVerification(TEXT("LeftShift"), false, 0);
			_health->Restore();
			UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(), TEXT("t.MaxFPS 0"));
			auto const report = FString::Printf(TEXT("{\"passed\":%s,\"scenarios\":[%s]}"), _passed ? TEXT("true") : TEXT("false"), *FString::Join(_reports, TEXT(",")));
			FFileHelper::SaveStringToFile(report, *(FPaths::ProjectSavedDir() / TEXT("DodgeVerification.json")));
			UE_LOG(LogTemp, Display, TEXT("DODGE_CHECK %s"), _passed ? TEXT("PASS") : TEXT("FAIL"));
			UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(), TEXT("quit"));
		}
	}
}

void UDodgeVerificationComponent::FinishScenario()
{
	auto const displacement = _rollEnd - _rollStart;
	auto const distance = displacement.Size2D();
	auto const lateTravel = _recoverySampled ? FVector::Dist2D(_recoveryPosition, _rollEnd) : 0.0;
	auto const runningTravel = _runningRecoverySeen ? FVector::Dist2D(_runningStart, _rollEnd) : 0.0;
	auto passed = _immune;
	if (_scenario == 3)
	{
		passed &= _rollCount == 0;
	}
	else
	{
		passed &= _rollCount == 1 && _damageRestored;
		passed &= _recoverySampled;
		if (_scenario == 1 || _scenario == 8)
		{
			passed &= _runningRecoverySeen && runningTravel > 5 && _finishedRollDuration > 0.84F;
		}
		else
		{
			passed &= !_runningRecoverySeen && lateTravel < 2.0 && _finishedRollDuration < 0.84F;
		}
		if (_scenario == 4)
		{
			passed &= displacement.X > 30 && displacement.X < 115;
		}
		else
		{
			passed &= distance > _dodge->_distance * 0.95F && distance < _dodge->_distance * 1.16F;
		}
		if (_scenario == 1)
		{
			// 현재 카메라의 기본 전방은 월드 +X에서 45도다.
			passed &= FVector::DotProduct(displacement.GetSafeNormal2D(), FVector(-1, 1, 0).GetSafeNormal()) > 0.98F;
		}
		if (_scenario == 2 || _scenario == 7)
		{
			passed &= _attackCancelled && displacement.Y < -_dodge->_distance * 0.95F;
		}
	}
	_passed &= passed;
	_reports.Add(FString::Printf(TEXT("{\"scenario\":%d,\"distance\":%.1f,\"late_travel\":%.2f,\"running_travel\":%.2f,\"duration\":%.3f,\"running_recovery\":%s,\"rolls\":%d,\"passed\":%s}"), _scenario, distance, lateTravel, runningTravel, _finishedRollDuration, _runningRecoverySeen ? TEXT("true") : TEXT("false"), _rollCount, passed ? TEXT("true") : TEXT("false")));
	UE_LOG(LogTemp, Display, TEXT("구르기 검사 %d: 거리=%.1f 달리기=%.2f 동작시간=%.3f 횟수=%d 무적=%d 결과=%s"), _scenario, distance, runningTravel, _finishedRollDuration, _rollCount, _immune, passed ? TEXT("통과") : TEXT("실패"));
	if (IsValid(_wall))
	{
		_wall->Destroy();
		_wall = nullptr;
	}
}
