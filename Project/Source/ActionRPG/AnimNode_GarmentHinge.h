#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimNodeBase.h"
#include "BoneContainer.h"
#include "AnimNode_GarmentHinge.generated.h"

USTRUCT(BlueprintType)
struct ACTIONRPG_API FGarmentHingeChain
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, Category = "의상") FBoneReference _root;
	UPROPERTY(EditAnywhere, Category = "의상") TArray<FBoneReference> _bones;
	UPROPERTY(EditAnywhere, Category = "의상") FBoneReference _thigh;
	UPROPERTY(EditAnywhere, Category = "의상") FBoneReference _knee;
	UPROPERTY(EditAnywhere, Category = "의상") FBoneReference _foot;
};

// 정점별 늘이기 대신 앞자락 전체를 허리 연결점에서 회전시킨다.
USTRUCT(BlueprintInternalUseOnly)
struct ACTIONRPG_API FAnimNode_GarmentHinge : public FAnimNode_Base
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, Category = "연결") FComponentSpacePoseLink _componentPose;
	UPROPERTY(EditAnywhere, Category = "의상") FBoneReference _hips;
	UPROPERTY(EditAnywhere, Category = "의상") TArray<FGarmentHingeChain> _chains;
	UPROPERTY(EditAnywhere, Category = "머리카락") TArray<FBoneReference> _hairBones;
	UPROPERTY(EditAnywhere, Category = "의상") FVector _forwardAxis = FVector(0, 1, 0);
	UPROPERTY(EditAnywhere, Category = "의상") float _surfaceOffset = 3.0F;
	UPROPERTY(EditAnywhere, Category = "의상") float _legRadius = 10.0F;
	UPROPERTY(EditAnywhere, Category = "의상") float _maximumAngle = 85.0F;
	UPROPERTY(EditAnywhere, Category="무기", meta=(PinShownByDefault)) float _weaponGripAlpha = 0;
	UPROPERTY(EditAnywhere, Category="무기") FVector _rightPalmLocal = FVector(2.6,0,13);
	UPROPERTY(EditAnywhere, Category="무기") FVector _leftPalmLocal = FVector(-2.6,0,12);
	UPROPERTY(EditAnywhere, Category="무기") FVector _rightGripAxis = FVector(0,-1,0);
	UPROPERTY(EditAnywhere, Category="무기") FVector _leftGripAxis = FVector(0,-1,0);
	UPROPERTY(EditAnywhere, Category="무기") float _gripSpacing = 11;
	virtual void Initialize_AnyThread(FAnimationInitializeContext const& context) override;
	virtual void CacheBones_AnyThread(FAnimationCacheBonesContext const& context) override;
	virtual void Update_AnyThread(FAnimationUpdateContext const& context) override;
	virtual void EvaluateComponentSpace_AnyThread(FComponentSpacePoseContext& output) override;
private:
	FBoneReference _gripLeftArm;
	FBoneReference _gripLeftForeArm;
	FBoneReference _gripLeftHand;
	FBoneReference _gripRightHand;
	float _deltaSeconds = 0.0F;
	TArray<float> _angles;
};
