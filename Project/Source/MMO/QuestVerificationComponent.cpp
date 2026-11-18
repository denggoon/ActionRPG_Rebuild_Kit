#include "QuestVerificationComponent.h"
#include "QuestProgressComponent.h"
#include "QuestDefinition.h"
#include "TestLevelCharacter.h"
#include "CombatHitDetectionComponent.h"
#include "CombatHealthComponent.h"
#include "CharacterCombatComponent.h"
#include "CharacterDodgeComponent.h"
#include "CharacterTargetingComponent.h"
#include "TargetableComponent.h"
#include "IdleVariationComponent.h"
#include "TrainingDummyActor.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void UQuestVerificationComponent::Initialize(ATestLevelCharacter& character)
{
	_character = &character;
	_quest = character.FindComponentByClass<UQuestProgressComponent>();
	_hits = character.FindComponentByClass<UCombatHitDetectionComponent>();
	_targeting = character.FindComponentByClass<UCharacterTargetingComponent>();
	_idle = character.FindComponentByClass<UIdleVariationComponent>();
	_start = GetWorld()->GetTimeSeconds();
	FTimerManagerTimerParameters parameters;
	parameters.bLoop = true;
	parameters.bMaxOncePerFrame = true;
	GetWorld()->GetTimerManager().SetTimer(_timer, this, &UQuestVerificationComponent::Update, 0.02F, parameters);
}

void UQuestVerificationComponent::Record(bool const result, FString const& name)
{
	++_checks;
	_passed &= result;
	UE_LOG(LogTemp, Display, TEXT("의뢰 검사 %d %s: %s"), _checks, *name, result ? TEXT("통과") : TEXT("실패"));
}

void UQuestVerificationComponent::CheckRules()
{
	Record(IsValid(_quest->_definition) && _quest->_definition->_objectives.Num() == 3, TEXT("의뢰 데이터"));
	auto const send = [&](TObjectPtr<AActor> const target, int32 const stage, int32 const cycle, int32 const serial,
		ECombatHitPosition const position = ECombatHitPosition::Front, ECombatHitSource const source = ECombatHitSource::DirectBlade, float const damage = 100)
	{
		FConfirmedCombatHit event;
		event._target = target;
		event._stage = stage;
		event._comboCycle = cycle;
		event._result._attackSerial = serial;
		event._result._position = position;
		event._result._source = source;
		event._result._appliedDamage = damage;
		_hits->_onConfirmedHit.Broadcast(event);
	};
	send(_target, 1, 1, 1, ECombatHitPosition::Rear);
	Record(_quest->GetState() == EQuestState::Available && _quest->GetCount(1) == 0 && !_quest->Complete(), TEXT("수락 전 제외"));
	_character->ExecuteHudActionForVerification(TEXT("QuestAction"), TEXT(""), 0);
	Record(_quest->GetState() == EQuestState::Active && !_quest->Accept(), TEXT("HUD 수락과 중복 거부"));
	TObjectPtr<UCharacterDodgeComponent> const dodge = _character->FindComponentByClass<UCharacterDodgeComponent>();
	dodge->_onQuickStepStarted.Broadcast();
	Record(_quest->GetCount(2) == 0, TEXT("비주목 퀵스텝 제외"));
	send(_target, 1, 2, 2);
	send(_target, 2, 3, 3);
	send(_target, 3, 3, 4);
	Record(_quest->GetCount(0) == 0, TEXT("다른 콤보 회차 제외"));
	send(_target, 1, 4, 5);
	send(_second, 2, 4, 6);
	send(_second, 3, 4, 7);
	Record(_quest->GetCount(0) == 0, TEXT("다른 표적 합산 제외"));
	send(_target, 1, 5, 8);
	send(_target, 2, 5, 9);
	Record(_quest->ReloadProgress(), TEXT("진행 중 복원"));
	send(_target, 3, 5, 10);
	Record(_quest->GetCount(0) == 0, TEXT("임시 콤보는 저장 제외"));
	send(_target, 1, 6, 11);
	send(_target, 2, 6, 12);
	send(_target, 3, 6, 13);
	send(_target, 3, 6, 13);
	Record(_quest->GetCount(0) == 1, TEXT("순서 콤보와 중복 방지"));
	send(_target, 0, 7, 14, ECombatHitPosition::Rear, ECombatHitSource::GroundImpact);
	send(_target, 1, 7, 15, ECombatHitPosition::Rear, ECombatHitSource::DirectBlade, 0);
	send(_character.Get(), 1, 7, 16, ECombatHitPosition::Rear);
	Record(_quest->GetCount(1) == 0, TEXT("충격파 무피해 비훈련 제외"));
	send(_target, 1, 8, 17, ECombatHitPosition::Rear);
	send(_second, 1, 8, 17, ECombatHitPosition::Rear);
	Record(_quest->GetCount(1) == 1, TEXT("복수 표적 후방 한 번"));
	_target->FindComponentByClass<UCombatHealthComponent>()->Restore();
	Record(_quest->GetCount(1) == 1, TEXT("허수아비 복구 진행 유지"));
	send(_target, 2, 8, 18, ECombatHitPosition::Rear);
	Record(_quest->ReloadProgress() && _quest->GetCount(0) == 1 && _quest->GetCount(1) == 2, TEXT("목표 횟수 저장 복원"));
	Record(!_quest->Complete(), TEXT("미달성 완료 거부"));
}

void UQuestVerificationComponent::Update()
{
	auto const time = GetWorld()->GetTimeSeconds() - _start;
	if (_phase < 0)
	{
		if (time < 3)
		{
			return;
		}
		if (FParse::Param(FCommandLine::Get(), TEXT("VerifyQuestRestore")))
		{
			Record(_quest->GetState() == EQuestState::Completed && _quest->GetCount(0) == 1 && _quest->GetCount(1) == 3 && _quest->GetCount(2) == 1, TEXT("프로세스 재실행 복원"));
			Finish();
			return;
		}
		for (TActorIterator<ATrainingDummyActor> iterator(GetWorld()); iterator; ++iterator)
		{
			_origin = iterator->GetActorLocation() - FVector(500, 0, 0);
			break;
		}
		_target = GetWorld()->SpawnActor<ATrainingDummyActor>(_origin, FRotator::ZeroRotator);
		_second = GetWorld()->SpawnActor<ATrainingDummyActor>(_origin + FVector(0, 200, 0), FRotator::ZeroRotator);
		_target->FindComponentByClass<UCombatHealthComponent>()->_maximumHealth = 10000;
		_target->FindComponentByClass<UCombatHealthComponent>()->Restore();
		CheckRules();
		_character->SetActorLocation(_origin + FVector(-150, 0, _character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2), false, nullptr, ETeleportType::TeleportPhysics);
		_character->SetActorRotation(FRotator::ZeroRotator);
		_character->SetCameraStateForVerification(0.4F, -45, 25);
		_phase = 0;
		_start = GetWorld()->GetTimeSeconds();
		return;
	}
	if (_phase == 0)
	{
		if (!_pressed && time > 0.3F)
		{
			_pressed = true;
			_character->RequestAttack();
		}
		if (time > 2)
		{
			Record(_quest->GetCount(1) == 3, TEXT("실제 후방 공격"));
			_character->FindComponentByClass<UCharacterCombatComponent>()->CancelAttack();
			_targeting->Select(*_target->FindComponentByClass<UTargetableComponent>());
			_phase = 1;
			_pressed = false;
			_start = GetWorld()->GetTimeSeconds();
		}
	}
	else if (_phase == 1)
	{
		if (!_pressed && time > 0.3F)
		{
			_pressed = true;
			_character->RequestQuickStep();
		}
		if (time > 1.2F)
		{
			Record(_quest->GetCount(2) == 1 && _quest->GetState() == EQuestState::Ready, TEXT("실제 주목 퀵스텝"));
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/QuestReady.png"), true, false);
			_phase = 2;
			_start = GetWorld()->GetTimeSeconds();
		}
	}
	else if (_phase == 2 && time > 0.3F)
	{
		_character->ExecuteHudActionForVerification(TEXT("QuestAction"), TEXT(""), 0);
		Record(_quest->GetState() == EQuestState::Completed && !_quest->Complete() && _quest->ReloadProgress() && _quest->GetState() == EQuestState::Completed, TEXT("HUD 완료 중복 거부 저장"));
		_targeting->Release();
		_idle->_delay = 1;
		Record(_idle->_montages.Num() == 6, TEXT("팔 스트레칭을 포함한 여섯 대기 모션 연결"));
		_phase = 3;
		_start = GetWorld()->GetTimeSeconds();
	}
	else if (_phase == 3 && _idle->IsPlaying())
	{
		_firstIdle = _idle->GetLastIndex();
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/IdleVariation.png"), true, false);
		_character->SetVirtualMovementInput(FVector2D(1, 0));
		_phase = 4;
		_start = GetWorld()->GetTimeSeconds();
	}
	else if (_phase == 4 && time > 0.3F)
	{
		Record(!_idle->IsPlaying(), TEXT("이동 입력으로 즉시 복귀"));
		_character->SetVirtualMovementInput(FVector2D::ZeroVector);
		_phase = 5;
		_start = GetWorld()->GetTimeSeconds();
	}
	else if (_phase == 5 && _idle->IsPlaying())
	{
		Record(_idle->GetLastIndex() != _firstIdle, TEXT("연속 동일 모션 제외"));
		_character->RequestAttack();
		_phase = 6;
		_start = GetWorld()->GetTimeSeconds();
	}
	else if (_phase == 6 && time > 0.3F)
	{
		Record(!_idle->IsPlaying(), TEXT("공격 입력으로 즉시 복귀"));
		Finish();
	}
	if (time > 12 && _phase >= 3)
	{
		Record(false, TEXT("대기 모션 시간 초과"));
		Finish();
	}
}

void UQuestVerificationComponent::Finish()
{
	GetWorld()->GetTimerManager().ClearTimer(_timer);
	auto const restore = FParse::Param(FCommandLine::Get(), TEXT("VerifyQuestRestore"));
	auto const report = FString::Printf(TEXT("{\"passed\":%s,\"checks\":%d,\"restore\":%s}"), _passed ? TEXT("true") : TEXT("false"), _checks, restore ? TEXT("true") : TEXT("false"));
	FFileHelper::SaveStringToFile(report, *(FPaths::ProjectSavedDir() / (restore ? TEXT("QuestRestoreVerification.json") : TEXT("QuestVerification.json"))));
	UE_LOG(LogTemp, Display, TEXT("QUEST_CHECK %s"), _passed ? TEXT("PASS") : TEXT("FAIL"));
	UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(), TEXT("quit"));
}
