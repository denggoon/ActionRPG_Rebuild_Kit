#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LocomotionAnimationEditorLibrary.generated.h"

class USkeletalMesh;
class UAnimSequence;
class UAnimBlueprint;

// 이동·점프 ABP 생성에 사용하는 설정.
USTRUCT(BlueprintType)
struct ACTIONRPGEDITOR_API FLocomotionBlueprintSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "로코모션")
	FString _blueprintName = TEXT("ABP_Locomotion");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "로코모션")
	FString _blendSpaceName = TEXT("BS_Movement");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "로코모션")
	TSubclassOf<UAnimInstance> _parentClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "로코모션")
	float _walkSpeed = 180.0F;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "로코모션")
	float _runSpeed = 450.0F;
};

// 클립 구간 추출과 이동·점프 ABP 생성 도구. 자세 보정은 AnimationPostureBaker에서 처리한다.
UCLASS()
class ACTIONRPGEDITOR_API ULocomotionAnimationEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "애니메이션 제작|로코모션")
	static bool MirrorIdleArm(TSoftObjectPtr<UAnimSequence> const clip);

	UFUNCTION(BlueprintCallable, Category = "애니메이션 제작|로코모션")
	static bool ConfigureIdleReturnTransitions(TSoftObjectPtr<UAnimBlueprint> const blueprint);

	UFUNCTION(BlueprintCallable, Category = "애니메이션 제작|로코모션")
	static bool BakeUprightIdle(TSoftObjectPtr<UAnimSequence> const clip);

	UFUNCTION(BlueprintCallable, Category = "애니메이션 제작|로코모션")
	static bool MatchIdleBoundaries(TSoftObjectPtr<UAnimSequence> const clip,
		TSoftObjectPtr<UAnimSequence> const idle, bool const blendIn, float const recoveryDuration = 0.25F);

	// 기본 대기와 착지의 발 기준을 통일하고 다리 길이를 유지해 베이크한다.
	UFUNCTION(BlueprintCallable, Category = "애니메이션 제작|로코모션")
	static bool BakePlantedStance(TSoftObjectPtr<UAnimSequence> clip, bool const landing);

	UFUNCTION(BlueprintCallable, Category = "애니메이션 제작|로코모션")
	static bool UseStrideSpeed(TSoftObjectPtr<UAnimBlueprint> blueprint);

	// 기존 그래프를 유지하고 착지에서 이동으로 넘어가는 전환을 추가한다.
	UFUNCTION(BlueprintCallable, Category = "애니메이션 제작|로코모션")
	static bool EnsureLandingMovementTransition(TSoftObjectPtr<UAnimBlueprint> blueprint);

	// 기존 상태와 전환 설정을 유지하면서 최종 포즈 경로에 관성 블렌딩 노드를 연결한다.
	UFUNCTION(BlueprintCallable, Category = "애니메이션 제작|로코모션")
	static bool EnsureInertializationNode(TSoftObjectPtr<UAnimBlueprint> blueprint);

	UFUNCTION(BlueprintCallable, Category = "애니메이션 제작|로코모션")
	static bool BuildLocomotionBlueprint(FString const& folder, TSoftObjectPtr<USkeletalMesh> mesh,
		TArray<TSoftObjectPtr<UAnimSequence>> const& clips, FLocomotionBlueprintSettings const& settings);

	UFUNCTION(BlueprintCallable, Category = "애니메이션 제작|로코모션")
	static bool BakeInPlaceClip(TSoftObjectPtr<UAnimSequence> source, FString const& path,
		float const startTime, float const endTime, float const playbackRate,
		bool const airbornePose, bool const clampRootHeight);
};
