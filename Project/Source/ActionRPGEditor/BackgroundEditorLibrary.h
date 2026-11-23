#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BackgroundEditorLibrary.generated.h"

// 배경 편입 시 필요한 편집기 전용 데이터 보정이다.
UCLASS()
class ACTIONRPGEDITOR_API UBackgroundEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	static int32 ExcludeWorldTextureFromStreaming(UWorld& world, FString const& texturePath);

	UFUNCTION(BlueprintCallable, Category = "MMO|Background")
	static bool RebuildCurrentLevelTextureStreaming();

	UFUNCTION(BlueprintPure, Category = "MMO|Background")
	static int32 GetCurrentLevelTextureStreamingEntryCount(FString const& texturePath);

	UFUNCTION(BlueprintCallable, Category = "MMO|Background")
	static int32 ExcludeCurrentLevelTextureFromStreaming(FString const& texturePath);

	UFUNCTION(BlueprintPure, Category = "MMO|Background")
	static FString GetTextureLightingGuid(FString const& texturePath);

	UFUNCTION(BlueprintCallable, Category = "MMO|Background")
	static bool RegenerateTextureLightingGuid(FString const& texturePath);
};
