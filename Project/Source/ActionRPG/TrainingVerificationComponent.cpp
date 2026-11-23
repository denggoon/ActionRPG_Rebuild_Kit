#include "TrainingVerificationComponent.h"
#include "TestLevelCharacter.h"
#include "TrainingDummyActor.h"
#include "CharacterCombatComponent.h"
#include "WeaponPresentationComponent.h"
#include "CombatHealthComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "CharacterAttackSet.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void UTrainingVerificationComponent::Initialize(ATestLevelCharacter& character)
{
	_character = &character;
	_combat = character.FindComponentByClass<UCharacterCombatComponent>();
	for (TActorIterator<ATrainingDummyActor> iterator(GetWorld()); iterator; ++iterator)
	{
		_target = *iterator;
		break;
	}
	if (!IsValid(_target))
	{
		UE_LOG(LogTemp, Error, TEXT("TRAINING_CHECK FAIL: 훈련 표적이 없습니다"));
		return;
	}
	_health = _target->FindComponentByClass<UCombatHealthComponent>();
	_origin = _target->GetActorLocation();
	_start = GetWorld()->GetTimeSeconds();
	FTimerManagerTimerParameters parameters;
	parameters.bLoop = true;
	parameters.bMaxOncePerFrame = true;
	GetWorld()->GetTimerManager().SetTimer(_timer, this, &UTrainingVerificationComponent::Update, 1.0F / 120.0F, parameters);
}

void UTrainingVerificationComponent::BeginScenario()
{
	_character->InjectInputForVerification(TEXT("LeftMouseButton"), false, 0);
	_character->SetVirtualMovementInput(FVector2D::ZeroVector);
	_combat->CancelAttack();
	_character->GetCharacterMovement()->StopMovementImmediately();
	_character->SetActorLocation(_origin + FVector(_scenario == 0 ? -650 : -150, 0,
		_character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2), false, nullptr, ETeleportType::TeleportPhysics);
	_character->SetActorRotation(FRotator::ZeroRotator);
	_health->_maximumHealth = _scenario == 6 ? 100 : 10000;
	_health->_autoRestore = _scenario == 6;
	_health->Restore();
	_hitStages.Reset();
	_hitsBySerial.Reset();
	_previousHits = 0;
	_pressed = false;
	_doubleJumped = false;
	_airRequested = false;
	_sawDefeat = false;
	_start = GetWorld()->GetTimeSeconds();
	UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(), _scenario == 2 ? TEXT("t.MaxFPS 30") : TEXT("t.MaxFPS 60"));
	if (_scenario == 5)
	{
		_secondTarget = GetWorld()->SpawnActor<ATrainingDummyActor>(_origin + FVector(0, 95, 0), FRotator::ZeroRotator);
		_secondTarget->FindComponentByClass<UCombatHealthComponent>()->_maximumHealth = 10000;
		_secondTarget->FindComponentByClass<UCombatHealthComponent>()->Restore();
	}
	if (_scenario == 7)
	{
		TObjectPtr<AStaticMeshActor> const wall = GetWorld()->SpawnActor<AStaticMeshActor>(_origin + FVector(-80, 0, 110), FRotator::ZeroRotator);
		// 실행 중 메시와 크기를 설정할 수 있도록 검사용 벽만 이동 가능하게 만든다.
		wall->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		wall->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		wall->SetActorScale3D(FVector(0.2, 3, 2.2));
		wall->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		wall->GetStaticMeshComponent()->SetCollisionObjectType(ECC_WorldStatic);
		_wall = wall;
	}
	_character->SetCameraStateForVerification(0.2F, 0, 25);
}

void UTrainingVerificationComponent::Update()
{
	if (!_character.IsValid())
	{
		GetWorld()->GetTimerManager().ClearTimer(_timer);
		return;
	}
	if (_scenario < 0)
	{
		if (GetWorld()->GetTimeSeconds() - _start < 2 || _character->GetCharacterMovement()->IsFalling())
		{
			return;
		}
		_scenario = 0;
		BeginScenario();
	}
	auto const time = GetWorld()->GetTimeSeconds() - _start;
	auto const stage = _combat->GetAttackStage();
	auto const hits = _health->GetHitCount();
	if (time > 0.3F && time < 1.5F && stage > 0)
	{
		FVector base;
		FVector tip;
		_combat->GetPresentation()->GetBladeSegment(base, tip);
		UE_LOG(LogTemp, Verbose, TEXT("훈련 검날 구간 %d 단계 %d 진행 %.2f: 밑=%s 끝=%s 표적=%s"),
			_scenario, stage, _combat->GetAttackProgress(), *base.ToString(), *tip.ToString(), *_origin.ToString());
		auto const mesh = _character->GetMesh();
		UE_LOG(LogTemp, Verbose, TEXT("훈련 자세: 메시=%s 틱=%d 정지=%d 뼈중지=%d 오른손=%s(%d) 왼손=%s(%d)"),
			*mesh->GetName(), mesh->IsComponentTickEnabled(), mesh->bPauseAnims, mesh->bNoSkeletonUpdate,
			*_combat->_attackSet->_rightHandBone.ToString(), mesh->GetBoneIndex(_combat->_attackSet->_rightHandBone),
			*_combat->_attackSet->_leftHandBone.ToString(), mesh->GetBoneIndex(_combat->_attackSet->_leftHandBone));
	}
	if (hits > _previousHits)
	{
		_hitStages.Add(stage);
		_hitsBySerial.FindOrAdd(_combat->GetAttackSerial()) += hits - _previousHits;
	}
	_previousHits = hits;
	_sawDefeat |= _health->IsDefeated();
	if (!_pressed && time > 0.25F)
	{
		_pressed = true;
		if (_scenario == 3 || _scenario == 4)
		{
			_character->RequestJump();
		}
		else if (_scenario == 6)
		{
			_character->ExecuteHudActionForVerification(TEXT("ShowPreview"), TEXT("공격"), 0);
		}
		else
		{
			TObjectPtr<APlayerController> const controller = Cast<APlayerController>(_character->GetController());
			int32 width = 0;
			int32 height = 0;
			controller->GetViewportSize(width, height);
			controller->SetMouseLocation(width / 2, height / 2);
			_character->InjectInputForVerification(TEXT("LeftMouseButton"), true, 1);
		}
	}
	if (_scenario == 4 && time > 0.5F && !_doubleJumped)
	{
		_doubleJumped = true;
		_character->RequestJump();
	}
	if ((_scenario == 3 || _scenario == 4) && time > (_scenario == 4 ? 0.65F : 0.45F) && !_airRequested)
	{
		_airRequested = _character->RequestAttack();
		_character->StopJumping();
	}
	if (time > 1.7F && time < 1.85F && _scenario == 1)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/TrainingHit.png"), true, false);
	}
	// 헛스윙은 한 번만 입력한다. 연속 공격의 전진으로 사거리 안에 들어오는 상황과 구분한다.
	if (time > 3.2F || (_scenario == 0 && time > 0.35F))
	{
		_character->InjectInputForVerification(TEXT("LeftMouseButton"), false, 0);
	}
	if (time > 4.5F)
	{
		FinishScenario();
		++_scenario;
		if (_scenario >= 8)
		{
			Finish();
		}
		else
		{
			BeginScenario();
		}
	}
}

void UTrainingVerificationComponent::FinishScenario()
{
	auto passed = true;
	auto const hits = _health->GetHitCount();
	for (auto const& entry : _hitsBySerial)
	{
		passed &= entry.Value <= 1;
	}
	if (_scenario == 0 || _scenario == 7)
	{
		passed &= hits == 0;
	}
	else if (_scenario == 3 || _scenario == 4)
	{
		auto const hit = _health->GetLastHit();
		passed &= _airRequested && hits == 1 && FMath::IsNearlyEqual(hit._baseDamage, 220.0F) &&
			FMath::IsNearlyEqual(_health->GetTotalDamage(), hit._calculatedDamage);
		if (hit._source == ECombatHitSource::GroundImpact)
		{
			passed &= FMath::IsNearlyEqual(hit._multiplier, 1.0F);
		}
	}
	else if (_scenario == 6)
	{
		passed &= _sawDefeat && !_health->IsDefeated() && hits == 0 && FMath::IsNearlyEqual(_health->GetHealth(), 100.0F);
	}
	else
	{
		passed &= hits >= 3 && _hitStages.Contains(1) && _hitStages.Contains(2) && _hitStages.Contains(3);
		if (_scenario == 5)
		{
			passed &= _secondTarget->FindComponentByClass<UCombatHealthComponent>()->GetHitCount() > 0;
		}
	}
	_passed &= passed;
	_reports.Add(FString::Printf(TEXT("{\"scenario\":%d,\"hits\":%d,\"damage\":%.0f,\"passed\":%s}"),
		_scenario, hits, _health->GetTotalDamage(), passed ? TEXT("true") : TEXT("false")));
	UE_LOG(LogTemp, Display, TEXT("훈련 검증 구간 %d: 타격=%d 피해=%.0f 결과=%s"), _scenario, hits, _health->GetTotalDamage(), passed ? TEXT("통과") : TEXT("실패"));
	if (IsValid(_secondTarget))
	{
		_secondTarget->Destroy();
		_secondTarget = nullptr;
	}
	if (IsValid(_wall))
	{
		_wall->Destroy();
		_wall = nullptr;
	}
}

void UTrainingVerificationComponent::Finish()
{
	GetWorld()->GetTimerManager().ClearTimer(_timer);
	_character->InjectInputForVerification(TEXT("LeftMouseButton"), false, 0);
	_combat->CancelAttack();
	_health->_maximumHealth = 600;
	_health->_autoRestore = true;
	_health->Restore();
	UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(), TEXT("t.MaxFPS 0"));
	auto const report = FString::Printf(TEXT("{\"passed\":%s,\"scenarios\":[%s]}"), _passed ? TEXT("true") : TEXT("false"), *FString::Join(_reports, TEXT(",")));
	FFileHelper::SaveStringToFile(report, *(FPaths::ProjectSavedDir() / TEXT("TrainingVerification.json")));
	UE_LOG(LogTemp, Display, TEXT("TRAINING_CHECK %s"), _passed ? TEXT("PASS") : TEXT("FAIL"));
	if (GetWorld()->WorldType != EWorldType::PIE)
	{
		UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(), TEXT("quit"));
	}
}
