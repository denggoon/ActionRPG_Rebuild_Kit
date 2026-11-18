#include "TargetingVerificationComponent.h"
#include "TestLevelCharacter.h"
#include "TrainingDummyActor.h"
#include "TargetableComponent.h"
#include "CharacterTargetingComponent.h"
#include "CharacterTargetingSettings.h"
#include "CharacterDodgeComponent.h"
#include "CharacterCombatComponent.h"
#include "CameraOcclusionComponent.h"
#include "CombatHealthComponent.h"
#include "CharacterLocomotionAnimInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Camera/CameraComponent.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
	FVector2D CombinationInput(int32 const index)
	{
		static FVector2D const directions[] = {{0, 0}, {1, 0}, {-1, 0}, {0, -1}, {0, 1}, {1, -1}, {1, 1}, {-1, -1}, {-1, 1}};
		return directions[index % 9];
	}

	FName CombinationKey(int32 const action)
	{
		return action == 0 ? TEXT("SpaceBar") : action == 1 ? TEXT("LeftShift") : action == 2 ? TEXT("ThumbMouseButton") : TEXT("RightShift");
	}

	FName MovementKey(int32 const index)
	{
		static FName const keys[] = {TEXT("W"), TEXT("S"), TEXT("A"), TEXT("D"), TEXT("Up"), TEXT("Down"), TEXT("Left"), TEXT("Right")};
		return keys[index % 8];
	}
}

void UTargetingVerificationComponent::Initialize(ATestLevelCharacter& character)
{
	_character = &character;
	_targeting = character.FindComponentByClass<UCharacterTargetingComponent>();
	_dodge = character.FindComponentByClass<UCharacterDodgeComponent>();
	_combat = character.FindComponentByClass<UCharacterCombatComponent>();
	_health = character.FindComponentByClass<UCombatHealthComponent>();
	for (TActorIterator<ATrainingDummyActor> iterator(GetWorld()); iterator; ++iterator)
	{
		_origin = iterator->GetActorLocation() + FVector(-600, 0, 0);
		break;
	}
	_start = GetWorld()->GetTimeSeconds();
	FTimerManagerTimerParameters parameters;
	parameters.bLoop = true;
	parameters.bMaxOncePerFrame = true;
	GetWorld()->GetTimerManager().SetTimer(_timer, this, &UTargetingVerificationComponent::Update, 1.0F / 120, parameters);
}

void UTargetingVerificationComponent::BeginScenario()
{
	if (_scenario >= 20 && !_combinationFloor.IsValid())
	{
		// 조합 검사는 배경 장애물과 표적 충돌 때문에 이동 복귀가 오판되지 않도록 별도 평면에서 진행한다.
		_origin.Z += 2000;
		TObjectPtr<AStaticMeshActor> const floor = GetWorld()->SpawnActor<AStaticMeshActor>(_origin - FVector(0, 0, 50), FRotator::ZeroRotator);
		floor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		floor->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		floor->SetActorScale3D(FVector(80, 80, 1));
		floor->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		_combinationFloor = floor;
		_target->SetActorLocation(_origin);
		_second->SetActorLocation(_origin + FVector(0, 180, 0));
	}
	_character->InjectInputForVerification(TEXT("SpaceBar"), false, 0);
	_character->InjectInputForVerification(TEXT("Tab"), false, 0);
	_character->InjectInputForVerification(TEXT("E"), false, 0);
	_character->InjectInputForVerification(TEXT("Q"), false, 0);
	_character->InjectInputForVerification(TEXT("LeftShift"), false, 0);
	_character->InjectInputForVerification(TEXT("ThumbMouseButton"), false, 0);
	_character->InjectInputForVerification(TEXT("RightShift"), false, 0);
	for (int32 index = 0; index < 8; ++index)
	{
		_character->InjectInputForVerification(MovementKey(index), false, 0);
	}
	_character->SetVirtualMovementInput(FVector2D::ZeroVector);
	_targeting->Release();
	_combat->SetAttackHeld(false);
	_combat->CancelAttack();
	if (IsValid(_wall))
	{
		_wall->Destroy();
		_wall = nullptr;
	}
	TObjectPtr<UCombatHealthComponent> const targetHealth = _target->FindComponentByClass<UCombatHealthComponent>();
	targetHealth->_maximumHealth = 10000;
	targetHealth->_autoRestore = false;
	targetHealth->Restore();
	_health->_maximumHealth = 1000;
	_health->Restore();
	_character->GetCharacterMovement()->StopMovementImmediately();
	_character->SetActorLocation(_origin + FVector(-450, 0, _character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2), false, nullptr, ETeleportType::TeleportPhysics);
	if (_scenario >= 20 && _scenario < 110)
	{
		_target->SetActorEnableCollision(false);
		_second->SetActorEnableCollision(false);
	}
	else
	{
		_target->SetActorEnableCollision(true);
		_second->SetActorEnableCollision(true);
	}
	_character->SetActorRotation(FRotator::ZeroRotator);
	_character->SetCameraStateForVerification(0.1F, -45, 25);
	_targeting->Select(*_target->FindComponentByClass<UTargetableComponent>());
	if (_scenario == 0 || _scenario == 15)
	{
		_targeting->Release();
	}
	if (_scenario == 15 && !_targeting->UsesHoldMode())
	{
		_targeting->ToggleHoldMode();
	}
	if (_scenario != 15 && _targeting->UsesHoldMode())
	{
		_targeting->ToggleHoldMode();
	}
	_input = FVector2D::ZeroVector;
	_combinationStarts = 0;
	_combinationReleased = false;
	_combinationSecondPressed = false;
	_combinationDirectionValid = true;
	_combinationMovementSeen = false;
	_combinationAttackStarted = false;
	_focusFirstPressed = false;
	_focusApproached = false;
	_focusTargetPressed = false;
	if (_scenario >= 110)
	{
		_targeting->Release();
		_character->SetActorLocation(_origin - FVector(3000, 0, -(_character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2)), false, nullptr, ETeleportType::TeleportPhysics);
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
	if (_scenario == 2 || _scenario == 6)
	{
		_input = FVector2D(0, -1);
	}
	else if (_scenario == 3 || _scenario == 5)
	{
		_input = FVector2D(-1, 0);
	}
	else if (_scenario == 4 || _scenario == 10 || _scenario == 16)
	{
		_input = FVector2D(1, 0);
	}
	else if (_scenario == 7)
	{
		_input = FVector2D(0, 1);
	}
	if (_scenario == 10)
	{
		TObjectPtr<AStaticMeshActor> const wall = GetWorld()->SpawnActor<AStaticMeshActor>(_character->GetActorLocation() + FVector(95, 0, 30), FRotator::ZeroRotator);
		wall->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		wall->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		wall->SetActorScale3D(FVector(0.2, 3, 2.2));
		wall->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		_wall = wall;
	}
	if (_scenario == 17)
	{
		_savedCameraCollision = _character->GetCameraSetting(TEXT("CollisionEnabled"));
		_character->SetCameraSetting(TEXT("CollisionEnabled"), 1);
		TObjectPtr<AStaticMeshActor> const wall = GetWorld()->SpawnActor<AStaticMeshActor>(_character->GetActorLocation() + FVector(-200, 0, 100), FRotator::ZeroRotator);
		wall->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		wall->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		wall->SetActorScale3D(FVector(0.3, 5, 5));
		wall->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		_wall = wall;
	}
	if (_scenario == 19)
	{
		_targeting->Release();
		_character->SetActorLocation(_origin - FVector(3000, 0, -(_character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2)), false, nullptr, ETeleportType::TeleportPhysics);
	}
	auto const frameRate = _scenario >= 20 && _scenario < 110 ? ((_scenario - 20) / 9) % 3 : -1;
	UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(), _scenario == 16 || frameRate == 0 ? TEXT("t.MaxFPS 30")
		: frameRate == 2 ? TEXT("t.MaxFPS 120") : TEXT("t.MaxFPS 60"));
	_pressed = false;
	_observed = false;
	_stepSeen = false;
	_immuneSeen = false;
	_recoverySeen = false;
	_reverseSeen = false;
	_distance = 0;
	_facingDot = 1;
	_localSpeed = 0;
	_stepOrigin = _character->GetActorLocation();
	_start = GetWorld()->GetTimeSeconds();
}

void UTargetingVerificationComponent::UpdateCombination(float const time)
{
	if (_scenario >= 110)
	{
		auto const slateKey = [](FName const name)
		{
			auto const key = FKey(name);
			FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(key, FModifierKeysState(), 0, false, 0, 0));
			FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(key, FModifierKeysState(), 0, false, 0, 0));
		};
		if (!_focusFirstPressed && time > 0.3F)
		{
			_focusFirstPressed = true;
			slateKey(TEXT("Tab"));
		}
		if (!_focusApproached && time > 0.7F)
		{
			_focusApproached = true;
			_character->SetActorLocation(_origin + FVector(-450, 0, _character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2), false, nullptr, ETeleportType::TeleportPhysics);
			_character->SetActorRotation(FRotator::ZeroRotator);
			_character->SetCameraStateForVerification(0.1F, -45, 25);
		}
		if (!_focusTargetPressed && time > 1.1F)
		{
			_focusTargetPressed = true;
			slateKey(TEXT("Tab"));
		}
		if (!_pressed && time > 1.6F)
		{
			_pressed = true;
			if (_scenario >= 114)
			{
				FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(FKey(MovementKey(_scenario - 114)), FModifierKeysState(), 0, false, 0, 0));
			}
			else
			{
				slateKey(CombinationKey(_scenario - 110));
			}
		}
		if (_scenario >= 114)
		{
			_combinationMovementSeen |= _targeting->IsLocked() && _character->GetVelocity().Size2D() > 70;
			if (time > 2.8F)
			{
				FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(FKey(MovementKey(_scenario - 114)), FModifierKeysState(), 0, false, 0, 0));
			}
		}
		_observed |= _targeting->IsLocked();
		_stepSeen |= _dodge->IsDodging();
		if (_scenario < 114 && time > 2.55F)
		{
			_character->SetVirtualMovementInput(FVector2D(0, 1));
			_combinationMovementSeen |= _character->GetVelocity().Size2D() > 70;
		}
		return;
	}
	auto const index = _scenario - 20;
	auto const pair = index >= 54;
	auto const action = pair ? ((index - 54) / 9) / 2 : (index / 9) % 3;
	auto const secondAction = pair ? ((index - 54) / 9) % 2 : action;
	auto const attack = !pair && index >= 27;
	_input = CombinationInput(index);
	_character->SetVirtualMovementInput(time < 1.25F ? _input : FVector2D::ZeroVector);
	if (attack && !_combinationAttackStarted && time > 0.2F)
	{
		_combinationAttackStarted = _character->RequestAttack();
	}
	auto const press = [&](int32 const requestedAction)
	{
		// 일부러 반대 방향을 바라보게 해 표적 기준 입력과 회전 보간을 분리해 검사한다.
		_character->SetActorRotation(FRotator(0, 150, 0));
		auto const input = _input.IsNearlyZero() ? FVector2D(-1, 0) : _input;
		auto const forward = _targeting->GetForward();
		auto const right = FVector::CrossProduct(FVector::UpVector, forward);
		auto const vertical = FMath::Abs(input.X) >= FMath::Abs(input.Y);
		auto const expected = requestedAction == 0
			? (vertical ? forward * FMath::Sign(input.X) : right * FMath::Sign(input.Y))
			: (_input.IsNearlyZero() ? _character->GetActorForwardVector() : (forward * _input.X + right * _input.Y).GetSafeNormal());
		_stepOrigin = expected;
		_character->InjectInputForVerification(CombinationKey(requestedAction), true, 1);
	};
	if (!_pressed && time > 0.4F)
	{
		_pressed = true;
		press(action);
	}
	if (_pressed && !_combinationReleased && time > 0.5F)
	{
		_character->InjectInputForVerification(CombinationKey(action), false, 0);
		_combinationReleased = true;
	}
	if (pair && !_combinationSecondPressed && time > 1.35F)
	{
		_character->SetVirtualMovementInput(_input);
		press(secondAction);
		_combinationSecondPressed = true;
	}
	if (pair && time > 1.45F)
	{
		_character->InjectInputForVerification(CombinationKey(secondAction), false, 0);
	}
	auto const expectedCount = pair && _combinationSecondPressed ? 2 : 1;
	if (_dodge->IsDodging() && _combinationStarts < expectedCount)
	{
		++_combinationStarts;
		_combinationDirectionValid &= FVector::DotProduct(_stepOrigin, _dodge->GetDodgeDirection()) > 0.98;
		_observed |= !_combat->IsAttacking() && !_character->GetCharacterMovement()->IsFalling();
	}
	if (time > (pair ? 2.35F : 1.5F))
	{
		_character->SetVirtualMovementInput(_input.IsNearlyZero() ? FVector2D(1, 0) : _input);
		TObjectPtr<UCharacterLocomotionAnimInstance> const animation = Cast<UCharacterLocomotionAnimInstance>(_character->GetMesh()->GetAnimInstance());
		_combinationMovementSeen |= !_dodge->IsDodging() && _character->GetVelocity().Size2D() > 70 && IsValid(animation)
			&& animation->GetLocomotionState() == TEXT("GroundMovement");
	}
}

void UTargetingVerificationComponent::Update()
{
	if (_scenario < 0)
	{
		if (GetWorld()->GetTimeSeconds() - _start < 3)
		{
			return;
		}
		_target = GetWorld()->SpawnActor<ATrainingDummyActor>(_origin, FRotator(0, 180, 0));
		_second = GetWorld()->SpawnActor<ATrainingDummyActor>(_origin + FVector(0, 180, 0), FRotator(0, 180, 0));
		_scenario = FParse::Param(FCommandLine::Get(), TEXT("VerifyTargetingCamera")) ? 17 : FParse::Param(FCommandLine::Get(), TEXT("VerifyTargetingFocus")) ? 110 : 0;
		BeginScenario();
	}
	auto const time = GetWorld()->GetTimeSeconds() - _start;
	if (_scenario >= 20)
	{
		UpdateCombination(time);
	}
	if (_scenario < 20 && time > 0.1F && time < 0.4F)
	{
		_character->SetVirtualMovementInput(_input);
	}
	if (_scenario < 20 && !_pressed && time > 0.4F)
	{
		_pressed = true;
		_stepOrigin = _character->GetActorLocation();
		if (_scenario == 0 || _scenario == 15)
		{
			_character->InjectInputForVerification(TEXT("Tab"), true, 1);
		}
		else if (_scenario == 1)
		{
			_character->InjectInputForVerification(TEXT("E"), true, 1);
		}
		else if ((_scenario >= 4 && _scenario <= 10) || _scenario == 16)
		{
			if (_scenario == 9)
			{
				_character->RequestAttack();
			}
			_character->InjectInputForVerification(TEXT("SpaceBar"), true, 1);
		}
		else if (_scenario == 11)
		{
			_targeting->Release();
			_character->RequestJump();
		}
		else if (_scenario == 12)
		{
			_character->SetActorLocation(_stepOrigin - FVector(_targeting->_settings->_releaseDistance + 500, 0, 0), false, nullptr, ETeleportType::TeleportPhysics);
		}
		else if (_scenario == 13)
		{
			TObjectPtr<AStaticMeshActor> const wall = GetWorld()->SpawnActor<AStaticMeshActor>(_origin - FVector(200, 0, -80), FRotator::ZeroRotator);
			wall->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			wall->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			wall->SetActorScale3D(FVector(0.3, 4, 3));
			wall->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
			_wall = wall;
		}
		else if (_scenario == 14)
		{
			_target->FindComponentByClass<UCombatHealthComponent>()->ReceiveHit(10000, _origin, FVector::ForwardVector);
		}
		else if (_scenario == 18)
		{
			_character->InjectInputForVerification(TEXT("LeftShift"), true, 1);
		}
		else if (_scenario == 19)
		{
			_character->ToggleTargeting();
		}
	}
	if (_scenario == 15 && time > 0.8F)
	{
		_character->InjectInputForVerification(TEXT("Tab"), false, 0);
	}
	if (_scenario == 15 && time > 0.55F && time < 0.75F)
	{
		_observed |= _targeting->IsLocked();
	}
	if (_scenario == 1 && time > 0.6F)
	{
		_observed |= _targeting->GetTarget().IsValid() && _targeting->GetTarget()->GetOwner() != _target;
	}
	if (_scenario == 1 && time > 0.85F)
	{
		_character->InjectInputForVerification(TEXT("Q"), true, 1);
		_reverseSeen |= time > 1 && _targeting->GetTarget().IsValid() && _targeting->GetTarget()->GetOwner() == _target;
	}
	if (_scenario == 17 && time > 1)
	{
		TObjectPtr<UCameraComponent> const camera = _character->FindComponentByClass<UCameraComponent>();
		TObjectPtr<UCameraOcclusionComponent> const occlusion = _character->FindComponentByClass<UCameraOcclusionComponent>();
		// 벽 앞에서 PC 내부까지 당기던 이전 기준 대신 현재의 최소 거리 보호를 검사한다.
		_observed |= IsValid(occlusion) && !camera->GetComponentLocation().ContainsNaN()
			&& FVector::Distance(camera->GetComponentLocation(), _character->GetActorLocation() + FVector(0, 0, 35)) >= occlusion->_minimumDistance - 2
			&& _targeting->IsLocked();
	}
	if (_scenario == 18)
	{
		_observed |= _targeting->IsLocked() && _dodge->IsDodging() && !_dodge->IsQuickStepping();
	}
	if (_scenario == 19 && time > 1)
	{
		_observed |= !_targeting->IsLocked();
	}
	if (_scenario == 0 && time > 0.8F)
	{
		_observed |= _targeting->IsLocked();
	}
	if (_scenario == 2 || _scenario == 3)
	{
		if (time > 0.4F && time < 1.1F)
		{
			_character->SetVirtualMovementInput(_input);
			_facingDot = FMath::Min(_facingDot, static_cast<float>(FVector::DotProduct(_character->GetActorForwardVector(), _targeting->GetForward())));
			_localSpeed = _scenario == 2 ? FVector::DotProduct(_character->GetVelocity(), _character->GetActorRightVector()) : FVector::DotProduct(_character->GetVelocity(), _character->GetActorForwardVector());
			_observed |= _localSpeed < -100 && _facingDot > 0.95F;
		}
	}
	if (_scenario < 20 && _dodge->IsQuickStepping())
	{
		_stepSeen = true;
		_observed |= !_combat->IsAttacking() && !_character->GetCharacterMovement()->IsFalling();
		if (_health->IsInvulnerable())
		{
			_immuneSeen |= !_health->ReceiveHit(1, _origin, FVector::ForwardVector);
		}
		else
		{
			_recoverySeen |= _health->ReceiveHit(1, _origin, FVector::ForwardVector);
		}
	}
	if (_scenario < 20 && _stepSeen && !_dodge->IsDodging())
	{
		_character->SetVirtualMovementInput(FVector2D::ZeroVector);
		_distance = FVector::Dist2D(_stepOrigin, _character->GetActorLocation());
		_recoverySeen |= !_health->IsInvulnerable();
	}
	if (_scenario == 11)
	{
		_observed |= _character->GetCharacterMovement()->IsFalling();
	}
	if (time > 0.56F && time < 0.61F && (_scenario == 4 || _scenario == 6))
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Screenshots/TargetingStep%d.png"), _scenario), true, false);
	}
	if (time > 0.9F && time < 0.95F && _scenario == 3)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/TargetingBack.png"), true, false);
	}
	if (time > (_scenario >= 20 ? 2.9F : 1.65F))
	{
		FinishScenario();
		++_scenario;
		if (_scenario < 122 && !FParse::Param(FCommandLine::Get(), TEXT("VerifyTargetingCamera")))
		{
			BeginScenario();
		}
		else
		{
			_character->SetVirtualMovementInput(FVector2D::ZeroVector);
			_targeting->Release();
			GetWorld()->GetTimerManager().ClearTimer(_timer);
			auto const report = FString::Printf(TEXT("{\"passed\":%s,\"scenarios\":[%s]}"), _passed ? TEXT("true") : TEXT("false"), *FString::Join(_reports, TEXT(",")));
			FFileHelper::SaveStringToFile(report, *(FPaths::ProjectSavedDir() / TEXT("TargetingVerification.json")));
			UE_LOG(LogTemp, Display, TEXT("TARGETING_CHECK %s"), _passed ? TEXT("PASS") : TEXT("FAIL"));
			UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(), TEXT("quit"));
		}
	}
}

void UTargetingVerificationComponent::FinishScenario()
{
	if (_scenario == 17)
	{
		_character->SetCameraSetting(TEXT("CollisionEnabled"), _savedCameraCollision);
	}
	auto passed = _observed;
	if (_scenario >= 110)
	{
		passed = _observed && (_scenario >= 114 || _stepSeen) && _combinationMovementSeen && _targeting->IsLocked();
		_reports.Add(FString::Printf(TEXT("{\"scenario\":%d,\"targetAcquired\":%s,\"evadeStarted\":%s,\"movementResumed\":%s,\"passed\":%s}"),
			_scenario, _observed ? TEXT("true") : TEXT("false"), _stepSeen ? TEXT("true") : TEXT("false"),
			_combinationMovementSeen ? TEXT("true") : TEXT("false"), passed ? TEXT("true") : TEXT("false")));
		_passed &= passed;
		UE_LOG(LogTemp, Display, TEXT("실제 UI 입력 검사 %d: 주목=%d 회피=%d 이동=%d 결과=%d"), _scenario, _observed, _stepSeen, _combinationMovementSeen, passed);
		return;
	}
	if (_scenario >= 20)
	{
		auto const pair = _scenario >= 74;
		passed = _combinationStarts == (pair ? 2 : 1) && _combinationDirectionValid && _combinationMovementSeen
			&& _observed && _targeting->IsLocked() && !(_scenario >= 47 && _scenario < 74 && !_combinationAttackStarted);
		_reports.Add(FString::Printf(TEXT("{\"scenario\":%d,\"starts\":%d,\"directionValid\":%s,\"movementResumed\":%s,\"passed\":%s}"),
			_scenario, _combinationStarts, _combinationDirectionValid ? TEXT("true") : TEXT("false"),
			_combinationMovementSeen ? TEXT("true") : TEXT("false"), passed ? TEXT("true") : TEXT("false")));
		_passed &= passed;
		UE_LOG(LogTemp, Display, TEXT("주목 조합 검사 %d: 실행=%d 방향=%d 이동복귀=%d 결과=%d"), _scenario,
			_combinationStarts, _combinationDirectionValid, _combinationMovementSeen, passed);
		return;
	}
	if ((_scenario >= 4 && _scenario <= 10) || _scenario == 16)
	{
		passed = _stepSeen && _immuneSeen && _recoverySeen && _observed;
		// 지형 높이와 프레임 경계에 의한 평면 거리 차이는 5퍼센트 안에서 확인한다.
		passed &= _scenario == 10 ? _distance < 110 : FMath::IsNearlyEqual(_distance, _dodge->_quickStepDistance, _dodge->_quickStepDistance * 0.05F);
	}
	if (_scenario >= 12 && _scenario <= 15)
	{
		passed = !_targeting->IsLocked();
	}
	if (_scenario == 1 || _scenario == 2 || _scenario == 3 || _scenario == 18)
	{
		passed &= _targeting->IsLocked();
	}
	if (_scenario == 1)
	{
		passed &= _reverseSeen;
	}
	if (_scenario == 15)
	{
		passed &= _observed;
	}
	_passed &= passed;
	_reports.Add(FString::Printf(TEXT("{\"scenario\":%d,\"distance\":%.1f,\"facing\":%.3f,\"step\":%s,\"immune\":%s,\"passed\":%s}"), _scenario, _distance, _facingDot, _stepSeen ? TEXT("true") : TEXT("false"), _immuneSeen ? TEXT("true") : TEXT("false"), passed ? TEXT("true") : TEXT("false")));
	UE_LOG(LogTemp, Display, TEXT("주목 검사 %d: 거리=%.1f 주목=%d 퀵스텝=%d 무적=%d 결과=%s"), _scenario, _distance, _targeting->IsLocked(), _stepSeen, _immuneSeen, passed ? TEXT("통과") : TEXT("실패"));
}
