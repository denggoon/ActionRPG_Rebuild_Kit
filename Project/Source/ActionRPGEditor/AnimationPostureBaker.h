#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "AnimationPostureBaker.generated.h"

class UAnimSequence;

// 본 이름과 보정 값은 캐릭터별 제작 설정에서 제공하며 런타임에서는 사용하지 않는다.
USTRUCT(BlueprintType)
struct ACTIONRPGEDITOR_API FAnimationPostureSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "자세 보정")
	FName _neckBone;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "자세 보정")
	FName _headBone;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "자세 보정")
	FName _faceMarkerBone;

	// 목 축의 수직 성분에 대한 정면 성분의 비율이다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "자세 보정")
	float _neckForwardRatio = 0.0F;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "자세 보정")
	float _gazeMotionScale = 1.0F;

	// 0이면 얼굴의 위쪽 축을 바로 세우고, 1이면 원본의 좌우 기울기를 유지한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "자세 보정", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float _headRollMotionScale = 1.0F;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "자세 보정")
	float _gazeOffsetDegrees = 0.0F;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "자세 보정")
	float _minimumGazeDegrees = -89.0F;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "자세 보정")
	float _maximumGazeDegrees = 89.0F;

	// 크게 숙이는 공격에서는 상체와 목의 원래 관계를 보존하도록 보정량을 제한한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "자세 보정", meta = (ClampMin = "0", ClampMax = "180"))
	float _neckCorrectionLimitDegrees = 180.0F;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "자세 보정", meta = (ClampMin = "0", ClampMax = "180"))
	float _headCorrectionLimitDegrees = 180.0F;
};

// 기존 클립의 목과 머리 회전만 설정에 따라 베이크하는 에디터 전용 도구다.
UCLASS()
class ACTIONRPGEDITOR_API UAnimationPostureBaker : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "애니메이션 제작|자세 보정")
	static bool BakePosture(TSoftObjectPtr<UAnimSequence> clip, FAnimationPostureSettings const& settings);
};
