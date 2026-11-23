#include "QuestProgressComponent.h"
#include "QuestProgressSaveGame.h"
#include "CombatHitDetectionComponent.h"
#include "CharacterDodgeComponent.h"
#include "CharacterTargetingComponent.h"
#include "TargetableComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void UQuestProgressComponent::BeginPlay()
{
	Super::BeginPlay();
	PrimaryComponentTick.bCanEverTick = false;
#if !UE_BUILD_SHIPPING
	// 자동 검사에서는 사용자의 실제 의뢰 저장 슬롯에 접근하지 않는다.
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyQuest")) || FParse::Param(FCommandLine::Get(), TEXT("VerifyQuestRestore")))
	{
		_slot = TEXT("MMO_Quest_Verification");
		if (FParse::Param(FCommandLine::Get(), TEXT("VerifyQuest")))
		{
			UGameplayStatics::DeleteGameInSlot(_slot, 0);
		}
	}
	else if (FParse::Param(FCommandLine::Get(), TEXT("VerifyIdleReturn")) || FParse::Param(FCommandLine::Get(), TEXT("VerifyTraining")) || FParse::Param(FCommandLine::Get(), TEXT("VerifyDodge"))
		|| FParse::Param(FCommandLine::Get(), TEXT("VerifyTargeting")) || FParse::Param(FCommandLine::Get(), TEXT("VerifyDirectionalDamage")))
	{
		_slot = TEXT("MMO_Quest_Regression");
	}
#endif
	ReloadProgress();
	TObjectPtr<UCombatHitDetectionComponent> const hits = GetOwner()->FindComponentByClass<UCombatHitDetectionComponent>();
	TObjectPtr<UCharacterDodgeComponent> const dodge = GetOwner()->FindComponentByClass<UCharacterDodgeComponent>();
	if (IsValid(hits))
	{
		_hitHandle = hits->_onConfirmedHit.AddUObject(this, &UQuestProgressComponent::OnConfirmedHit);
	}
	if (IsValid(dodge))
	{
		_stepHandle = dodge->_onQuickStepStarted.AddUObject(this, &UQuestProgressComponent::OnQuickStep);
	}
}

void UQuestProgressComponent::EndPlay(EEndPlayReason::Type const reason)
{
	TObjectPtr<UCombatHitDetectionComponent> const hits = GetOwner()->FindComponentByClass<UCombatHitDetectionComponent>();
	TObjectPtr<UCharacterDodgeComponent> const dodge = GetOwner()->FindComponentByClass<UCharacterDodgeComponent>();
	if (IsValid(hits))
	{
		hits->_onConfirmedHit.Remove(_hitHandle);
	}
	if (IsValid(dodge))
	{
		dodge->_onQuickStepStarted.Remove(_stepHandle);
	}
	// 종료 시 아직 대기 중인 최신 진행도는 동기 저장으로 마무리한다.
	if (_saving || _savePending || _saveFailed)
	{
		WritePendingSave();
		UGameplayStatics::SaveGameToSlot(_snapshot, _slot, 0);
	}
	Super::EndPlay(reason);
}

int32 UQuestProgressComponent::GetRequired(int32 const index) const
{
	return IsValid(_definition) && _definition->_objectives.IsValidIndex(index) ? FMath::Max(1, _definition->_objectives[index]._required) : 1;
}

bool UQuestProgressComponent::ReloadProgress()
{
	if (IsSaving() || !IsValid(_definition))
	{
		return false;
	}
	_counts.Init(0, _definition->_objectives.Num());
	_state = EQuestState::Available;
	_comboStages.Reset();
	_comboCycle = INDEX_NONE;
	_rearAttacks.Reset();
	_loadFailed = false;
	if (UGameplayStatics::DoesSaveGameExist(_slot, 0))
	{
		TObjectPtr<UQuestProgressSaveGame> const saved = Cast<UQuestProgressSaveGame>(UGameplayStatics::LoadGameFromSlot(_slot, 0));
		if (!IsValid(saved) || saved->_version != 1 || saved->_questId != _definition->_questId || saved->_counts.Num() != _counts.Num())
		{
			_loadFailed = true;
			_notice = TEXT("의뢰 기록을 읽지 못했습니다. 기존 저장은 유지됩니다.");
			Publish();
			return false;
		}
		_state = saved->_state;
		for (int32 index = 0; index < _counts.Num(); ++index)
		{
			_counts[index] = FMath::Clamp(saved->_counts[index], 0, GetRequired(index));
		}
	}
	_notice.Empty();
	Publish();
	return true;
}

bool UQuestProgressComponent::Accept()
{
	if (_loadFailed || _state != EQuestState::Available || !IsValid(_definition) || _definition->_objectives.IsEmpty())
	{
		return false;
	}
	_state = EQuestState::Active;
	_notice = TEXT("훈련 의뢰를 수락했습니다.");
	Publish();
	QueueSave();
	return true;
}

bool UQuestProgressComponent::Complete()
{
	if (_state != EQuestState::Ready)
	{
		return false;
	}
	_state = EQuestState::Completed;
	_notice = TEXT("초급 전투 훈련을 완료했습니다.");
	Publish();
	QueueSave();
	return true;
}

void UQuestProgressComponent::OnConfirmedHit(FConfirmedCombatHit const& hit)
{
	if (_state != EQuestState::Active || !hit._target.IsValid() || !hit._target->ActorHasTag(TEXT("TrainingTarget"))
		|| hit._result._appliedDamage <= 0 || hit._result._source != ECombatHitSource::DirectBlade)
	{
		return;
	}
	if (_comboCycle != hit._comboCycle)
	{
		_comboStages.Reset();
		_comboCycle = hit._comboCycle;
	}
	if (hit._stage >= 1 && hit._stage <= 3 && hit._comboCycle >= 0)
	{
		auto& stages = _comboStages.FindOrAdd(hit._target);
		auto const expected = hit._stage == 1 ? 0 : (hit._stage == 2 ? 1 : 3);
		if (stages == expected)
		{
			stages |= 1 << (hit._stage - 1);
			if (stages == 7)
			{
				AddProgress(EQuestObjectiveKind::Combo);
			}
		}
	}
	if (hit._result._position == ECombatHitPosition::Rear && !_rearAttacks.Contains(hit._result._attackSerial))
	{
		_rearAttacks.Add(hit._result._attackSerial);
		AddProgress(EQuestObjectiveKind::RearHit);
	}
}

void UQuestProgressComponent::OnQuickStep()
{
	TObjectPtr<UCharacterTargetingComponent> const targeting = GetOwner()->FindComponentByClass<UCharacterTargetingComponent>();
	if (_state == EQuestState::Active && IsValid(targeting) && targeting->IsLocked() && targeting->GetTarget()->GetOwner()->ActorHasTag(TEXT("TrainingTarget")))
	{
		AddProgress(EQuestObjectiveKind::QuickStep);
	}
}

void UQuestProgressComponent::AddProgress(EQuestObjectiveKind const kind)
{
	if (!IsValid(_definition) || _state != EQuestState::Active)
	{
		return;
	}
	auto changed = false;
	for (int32 index = 0; index < _counts.Num(); ++index)
	{
		if (_definition->_objectives[index]._kind == kind && _counts[index] < GetRequired(index))
		{
			++_counts[index];
			changed = true;
			if (_counts[index] == GetRequired(index))
			{
				_notice = _definition->_objectives[index]._description.ToString() + TEXT(" 달성!");
			}
		}
	}
	if (!changed)
	{
		return;
	}
	auto ready = !_counts.IsEmpty();
	for (int32 index = 0; index < _counts.Num(); ++index)
	{
		ready &= _counts[index] >= GetRequired(index);
	}
	if (ready)
	{
		_state = EQuestState::Ready;
		_notice = TEXT("목표를 모두 달성했습니다. 의뢰 완료를 눌러주세요.");
	}
	Publish();
	QueueSave();
}

void UQuestProgressComponent::Publish()
{
	_onChanged.Broadcast();
}

void UQuestProgressComponent::RetrySave()
{
	if (_loadFailed)
	{
		ReloadProgress();
		return;
	}
	QueueSave();
}

void UQuestProgressComponent::WritePendingSave()
{
	_snapshot = NewObject<UQuestProgressSaveGame>();
	_snapshot->_questId = IsValid(_definition) ? _definition->_questId : NAME_None;
	_snapshot->_state = _state;
	_snapshot->_counts = _counts;
}

void UQuestProgressComponent::QueueSave()
{
	if (_loadFailed)
	{
		return;
	}
	if (_saving)
	{
		_savePending = true;
		return;
	}
	WritePendingSave();
	_saving = true;
	_savePending = false;
	// 상태 변경은 의뢰당 몇 번뿐이며, 작은 기록을 순서대로 저장해 종료 시 역전을 막는다.
	OnSaved(_slot, 0, UGameplayStatics::SaveGameToSlot(_snapshot, _slot, 0));
}

void UQuestProgressComponent::OnSaved(FString const& slot, int32 const user, bool const success)
{
	_saving = false;
	_saveFailed = !success;
	if (!success)
	{
		_notice = TEXT("의뢰 저장 실패. 저장 재시도를 눌러주세요.");
		Publish();
	}
	if (_savePending)
	{
		QueueSave();
	}
}
