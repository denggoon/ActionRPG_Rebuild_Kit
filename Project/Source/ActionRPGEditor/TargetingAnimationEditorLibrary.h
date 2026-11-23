#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TargetingAnimationEditorLibrary.generated.h"
class UAnimBlueprint;
class UAnimSequence;

// 기존 지상 이동 상태에 주목용 방향 이동만 추가한다.
UCLASS()
class ACTIONRPGEDITOR_API UTargetingAnimationEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "애니메이션 제작|주목")
	static bool ConfigureTargetingMovement(TSoftObjectPtr<UAnimBlueprint> blueprint, FString const& path,
		TArray<TSoftObjectPtr<UAnimSequence>> const& clips);
};
