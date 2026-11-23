#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CharacterCombatEditorLibrary.generated.h"
class UAnimMontage;
class UAnimSequence;
class UAnimBlueprint;
class ACharacter;

// 공격 클립과 몽타주를 만드는 에디터 도구.
UCLASS()
class ACTIONRPGEDITOR_API UCharacterCombatEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "공격 제작")
	static TSoftObjectPtr<UAnimMontage> BuildAttackMontage(TSoftObjectPtr<UAnimSequence> clip, FString const& path);
	UFUNCTION(BlueprintCallable, Category = "공격 제작")
	static bool EnsureAttackSlot(TSoftObjectPtr<UAnimBlueprint> blueprint);
	// PIE에만 임시 장애물을 만들며 레벨 에셋에는 저장하지 않는다.
	UFUNCTION(BlueprintCallable, Category = "공격 제작|검증")
	static bool SpawnMovementObstacleForVerification(TSoftObjectPtr<ACharacter> character);
};
