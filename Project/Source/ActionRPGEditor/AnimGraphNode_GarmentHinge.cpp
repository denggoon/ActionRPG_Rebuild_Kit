#include "AnimGraphNode_GarmentHinge.h"
#include "AnimationGraphSchema.h"
#include "Kismet2/BlueprintEditorUtils.h"

FPoseLinkMappingRecord UAnimGraphNode_GarmentHinge::GetLinkIDLocation(UScriptStruct const* const nodeType, UEdGraphPin* const sourcePin)
{
	// 기본 구현은 밑줄이 포함된 이름을 배열 핀으로 해석하므로 멤버 이름을 직접 매핑한다.
	if (sourcePin->PinName == GET_MEMBER_NAME_CHECKED(FAnimNode_GarmentHinge, _componentPose) && sourcePin->LinkedTo.Num() > 0)
	{
		TObjectPtr<UAnimGraphNode_Base> const linked = Cast<UAnimGraphNode_Base>(FBlueprintEditorUtils::FindFirstCompilerRelevantNode(sourcePin->LinkedTo[0]));
		if (linked)
		{
			return FPoseLinkMappingRecord::MakeFromMember(this, linked.Get(), FindFProperty<FStructProperty>(nodeType, sourcePin->PinName));
		}
	}
	return Super::GetLinkIDLocation(nodeType, sourcePin);
}
FText UAnimGraphNode_GarmentHinge::GetNodeTitle(ENodeTitleType::Type const type) const
{
	return FText::FromString(TEXT("앞자락 접촉과 헤어 변형 제한"));
}
FText UAnimGraphNode_GarmentHinge::GetTooltipText() const
{
	return FText::FromString(TEXT("앞자락은 허리에서 회전시켜 다리에 반응하고, 헤어의 누적 꺾임을 제한합니다."));
}
FString UAnimGraphNode_GarmentHinge::GetNodeCategory() const
{
	return TEXT("애니메이션|의상");
}
void UAnimGraphNode_GarmentHinge::CreateOutputPins()
{
	CreatePin(EGPD_Output, UAnimationGraphSchema::PC_Struct, FComponentSpacePoseLink::StaticStruct(), TEXT("Pose"));
}
