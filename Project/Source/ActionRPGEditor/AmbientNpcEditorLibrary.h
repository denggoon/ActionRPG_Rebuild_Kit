#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "AmbientNpcEditorLibrary.generated.h"

class UAnimSequence;
class UAnimBlueprint;
class USkeletalMesh;

UCLASS()
class ACTIONRPGEDITOR_API UAmbientNpcEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "주민 제작")
	static bool RetargetResidentClip(TSoftObjectPtr<UAnimSequence> const source, TSoftObjectPtr<USkeletalMesh> const mesh, FString const& path, bool const seated);
	UFUNCTION(BlueprintCallable, Category = "주민 제작")
	static TSoftObjectPtr<UAnimBlueprint> BuildIdleBlueprint(TSoftObjectPtr<UAnimSequence> const idle, FString const& path);
	UFUNCTION(BlueprintCallable, Category = "주민 제작")
	static bool ReduceSeatedLegLift(TSoftObjectPtr<UAnimSequence> const clip);
};
