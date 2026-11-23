#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PlayerAppearanceEditorLibrary.generated.h"
class UAnimBlueprint;

UCLASS()
class ACTIONRPGEDITOR_API UPlayerAppearanceEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	// 짧은 의상의 골격에 원래 캐릭터 전용 보조 물리를 남기지 않는다.
	UFUNCTION(BlueprintCallable, Category="캐릭터 제작")
	static bool ConfigureCompactBody(TSoftObjectPtr<UAnimBlueprint> blueprint, FVector const rightPalm = FVector(2.6,0,13),
		FVector const leftPalm = FVector(-2.6,0,12), FVector const rightAxis = FVector(0,-1,0),
		FVector const leftAxis = FVector(0,-1,0), float const spacing = 11);
};
