#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "QuestDefinition.generated.h"

UENUM(BlueprintType)
enum class EQuestState : uint8 { Available, Active, Ready, Completed };

UENUM(BlueprintType)
enum class EQuestObjectiveKind : uint8 { Combo, RearHit, QuickStep };

USTRUCT(BlueprintType)
struct FQuestObjectiveDefinition
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) EQuestObjectiveKind _kind = EQuestObjectiveKind::Combo;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText _description;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "1")) int32 _required = 1;
};

UCLASS(BlueprintType)
class ACTIONRPG_API UQuestDefinition : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName _questId = TEXT("TrainingBasics");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText _title = FText::FromString(TEXT("초급 전투 훈련"));
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText _description = FText::FromString(TEXT("석조 정자 옆 허수아비에서 콤보, 후방 공격과 주목 회피를 연습하세요."));
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FQuestObjectiveDefinition> _objectives;
};
