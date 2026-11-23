#pragma once
#include "CoreMinimal.h"
#include "AnimGraphNode_Base.h"
#include "AnimNode_GarmentHinge.h"
#include "AnimGraphNode_GarmentHinge.generated.h"

UCLASS()
class ACTIONRPGEDITOR_API UAnimGraphNode_GarmentHinge : public UAnimGraphNode_Base
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, Category = "의상") FAnimNode_GarmentHinge _node;
	virtual FText GetNodeTitle(ENodeTitleType::Type type) const override;
	virtual FText GetTooltipText() const override;
	virtual FString GetNodeCategory() const override;
	// 엔진에서 요구하는 가상 함수 선언.
	virtual FPoseLinkMappingRecord GetLinkIDLocation(UScriptStruct const* nodeType, UEdGraphPin* sourcePin) override;
protected:
	virtual void CreateOutputPins() override;
};
