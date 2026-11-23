#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "QuestDefinition.h"
#include "QuestProgressSaveGame.generated.h"

UCLASS()
class ACTIONRPG_API UQuestProgressSaveGame : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY(SaveGame) int32 _version = 1;
	UPROPERTY(SaveGame) FName _questId;
	UPROPERTY(SaveGame) EQuestState _state = EQuestState::Available;
	UPROPERTY(SaveGame) TArray<int32> _counts;
};
