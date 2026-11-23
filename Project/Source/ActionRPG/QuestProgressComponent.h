#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "QuestDefinition.h"
#include "QuestProgressComponent.generated.h"
struct FConfirmedCombatHit;
class UQuestProgressSaveGame;
DECLARE_MULTICAST_DELEGATE(FQuestProgressChanged);

// 훈련 목표는 성공한 전투 이벤트에서 집계하고 상태가 바뀔 때만 저장한다.
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class ACTIONRPG_API UQuestProgressComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, Category = "의뢰") TObjectPtr<UQuestDefinition> _definition;
	FQuestProgressChanged _onChanged;
	bool Accept();
	bool Complete();
	EQuestState GetState() const { return _state; }
	int32 GetCount(int32 const index) const { return _counts.IsValidIndex(index) ? _counts[index] : 0; }
	int32 GetRequired(int32 const index) const;
	FString GetNotice() const { return _notice; }
	bool IsSaving() const { return _saving || _savePending; }
	bool HasSaveFailed() const { return _saveFailed; }
	bool HasLoadFailed() const { return _loadFailed; }
	bool ReloadProgress();
	void RetrySave();
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type const reason) override;
private:
	void OnConfirmedHit(FConfirmedCombatHit const& hit);
	void OnQuickStep();
	void AddProgress(EQuestObjectiveKind const kind);
	void QueueSave();
	void WritePendingSave();
	void OnSaved(FString const& slot, int32 const user, bool const success);
	void Publish();
	EQuestState _state = EQuestState::Available;
	TArray<int32> _counts;
	int32 _comboCycle = INDEX_NONE;
	TMap<TWeakObjectPtr<AActor>, uint8> _comboStages;
	TSet<int32> _rearAttacks;
	FString _slot = TEXT("MMO_LocalQuest_v1");
	FString _notice;
	bool _saving = false;
	bool _savePending = false;
	bool _saveFailed = false;
	bool _loadFailed = false;
	UPROPERTY(Transient) TObjectPtr<UQuestProgressSaveGame> _snapshot;
	FDelegateHandle _hitHandle;
	FDelegateHandle _stepHandle;
};
