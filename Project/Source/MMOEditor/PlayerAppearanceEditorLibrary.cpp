#include "PlayerAppearanceEditorLibrary.h"
#include "Animation/AnimBlueprint.h"
#include "AnimGraphNode_RigidBody.h"
#include "AnimGraphNode_GarmentHinge.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"

bool UPlayerAppearanceEditorLibrary::ConfigureCompactBody(TSoftObjectPtr<UAnimBlueprint> blueprint,FVector const rightPalm,
	FVector const leftPalm,FVector const rightAxis,FVector const leftAxis,float const spacing)
{
	TObjectPtr<UAnimBlueprint> const target = blueprint.LoadSynchronous();
	if (!IsValid(target))
	{
		return false;
	}
	auto graphs = target->FunctionGraphs;
	for (int32 index=0;index<graphs.Num();++index)
	{
		auto const graph = graphs[index];
		graphs.Append(graph->SubGraphs);
		auto const nodes = graph->Nodes;
		for (auto const& node : nodes)
		{
			TObjectPtr<UAnimGraphNode_GarmentHinge> const hinge = Cast<UAnimGraphNode_GarmentHinge>(node);
			if (IsValid(hinge))
			{
				hinge->_node._chains.Reset();
				hinge->_node._hairBones.Reset();
				hinge->_node._rightPalmLocal=rightPalm;
				hinge->_node._leftPalmLocal=leftPalm;
				hinge->_node._rightGripAxis=rightAxis;
				hinge->_node._leftGripAxis=leftAxis;
				hinge->_node._gripSpacing=spacing;
			}
			TObjectPtr<UAnimGraphNode_RigidBody> const rigid = Cast<UAnimGraphNode_RigidBody>(node);
			if (IsValid(rigid))
			{
				auto& input = *rigid->FindPinChecked(TEXT("ComponentPose"));
				auto& output = *rigid->FindPinChecked(TEXT("Pose"));
				if (input.LinkedTo.Num()==1)
				{
					auto& source = *input.LinkedTo[0];
					auto const consumers = output.LinkedTo;
					input.BreakAllPinLinks();
					output.BreakAllPinLinks();
					for (auto const& consumer : consumers)
					{
						source.MakeLinkTo(consumer);
					}
					FBlueprintEditorUtils::RemoveNode(target,rigid,true);
				}
			}
		}
	}
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(target);
	FKismetEditorUtilities::CompileBlueprint(target);
	target->MarkPackageDirty();
	return target->Status != BS_Error;
}
