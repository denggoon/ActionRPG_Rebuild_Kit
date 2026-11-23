#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SecondaryMotionEditorLibrary.generated.h"

class UAnimBlueprint;
class USkeletalMesh;
class USkeletalMeshComponent;

// 보조 본용 PhysicsAsset과 ABP 물리 노드를 생성한다.
UCLASS()
class ACTIONRPGEDITOR_API USecondaryMotionEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// 스키닝 표면의 접촉 상태와 GPU 보정 마스크를 검사한다.
	UFUNCTION(BlueprintCallable, Category = "애니메이션|보조 움직임")
	static FString InspectGarmentContact(TSoftObjectPtr<USkeletalMeshComponent> component, int32 lod);

	UFUNCTION(BlueprintCallable, Category = "애니메이션|보조 움직임")
	static bool ConfigurePerformanceLODs(TSoftObjectPtr<USkeletalMesh> mesh);

	UFUNCTION(BlueprintCallable, Category = "애니메이션|보조 움직임")
	static bool ConfigureSecondaryMotion(TSoftObjectPtr<USkeletalMesh> mesh,
		TSoftObjectPtr<USkeletalMesh> original, TSoftObjectPtr<UAnimBlueprint> blueprint,
		FString const& physicsPath);
};
