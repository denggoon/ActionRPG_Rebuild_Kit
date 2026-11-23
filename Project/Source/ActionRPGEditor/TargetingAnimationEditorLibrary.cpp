#include "TargetingAnimationEditorLibrary.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimSequence.h"
#include "Animation/BlendSpace.h"
#include "AnimGraphNode_StateMachine.h"
#include "AnimGraphNode_BlendSpacePlayer.h"
#include "AnimGraphNode_BlendListByBool.h"
#include "AnimStateNode.h"
#include "AnimationStateMachineGraph.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/PackageName.h"

namespace
{
	template<typename T> TObjectPtr<T> AddTargetingNode(UEdGraph& graph)
	{
		TObjectPtr<T> const node = NewObject<T>(&graph);
		graph.AddNode(node, false, false);
		node->CreateNewGuid();
		node->PostPlacedNewNode();
		node->AllocateDefaultPins();
		return node;
	}
	void ConnectTargetingVariable(UEdGraph& graph, FName const name, UEdGraphPin& pin)
	{
		auto const variable = AddTargetingNode<UK2Node_VariableGet>(graph);
		variable->VariableReference.SetSelfMember(name);
		variable->ReconstructNode();
		variable->FindPinChecked(name)->MakeLinkTo(&pin);
	}
	void ConnectMovementPlayRate(UEdGraph& graph, UAnimGraphNode_BlendSpacePlayer& player)
	{
		for (auto& property : player.ShowPinForProperties)
		{
			if (property.PropertyName == TEXT("PlayRate"))
			{
				property.bShowPin = true;
			}
		}
		player.ReconstructNode();
		auto& pin = *player.FindPinChecked(TEXT("PlayRate"));
		if (pin.LinkedTo.IsEmpty())
		{
			ConnectTargetingVariable(graph, TEXT("_movementPlayRate"), pin);
		}
	}
}

bool UTargetingAnimationEditorLibrary::ConfigureTargetingMovement(TSoftObjectPtr<UAnimBlueprint> blueprint,
	FString const& path, TArray<TSoftObjectPtr<UAnimSequence>> const& clips)
{
	TObjectPtr<UAnimBlueprint> const target = blueprint.LoadSynchronous();
	if (!IsValid(target) || clips.Num() != 5)
	{
		return false;
	}
	TArray<TObjectPtr<UAnimSequence>> sequences;
	for (auto const& clip : clips)
	{
		sequences.Add(clip.LoadSynchronous());
		if (!IsValid(sequences.Last()))
		{
			return false;
		}
	}
	TObjectPtr<UBlendSpace> blend = LoadObject<UBlendSpace>(nullptr, *path);
	if (!IsValid(blend))
	{
		blend = NewObject<UBlendSpace>(CreatePackage(*path), *FPackageName::GetLongPackageAssetName(path), RF_Public | RF_Standalone);
		FAssetRegistryModule::AssetCreated(blend);
	}
	blend->SetSkeleton(sequences[0]->GetSkeleton());
	for (int32 index = blend->GetNumberOfBlendSamples() - 1; index >= 0; --index)
	{
		blend->DeleteSample(index);
	}
	auto const& property = *FindFProperty<FStructProperty>(UBlendSpace::StaticClass(), TEXT("BlendParameters"));
	for (int32 axis = 0; axis < 2; ++axis)
	{
		auto& parameter = *property.ContainerPtrToValuePtr<FBlendParameter>(blend.Get(), axis);
		parameter.DisplayName = axis == 0 ? TEXT("전후 속도") : TEXT("좌우 속도");
		parameter.Min = -180;
		parameter.Max = 180;
		parameter.GridNum = 4;
	}
	blend->AddSample(sequences[0], FVector::ZeroVector);
	blend->AddSample(sequences[1], FVector(180, 0, 0));
	blend->AddSample(sequences[2], FVector(-180, 0, 0));
	blend->AddSample(sequences[3], FVector(0, -180, 0));
	blend->AddSample(sequences[4], FVector(0, 180, 0));
	blend->ValidateSampleData();
	blend->ResampleData();
	blend->MarkPackageDirty();
	for (auto const& graph : target->FunctionGraphs)
	{
		for (auto const& node : graph->Nodes)
		{
			TObjectPtr<UAnimGraphNode_StateMachine> const machine = Cast<UAnimGraphNode_StateMachine>(node);
			if (!IsValid(machine) || machine->EditorStateMachineGraph->GetFName() != TEXT("이동과 점프"))
			{
				continue;
			}
			for (auto const& stateNode : machine->EditorStateMachineGraph->Nodes)
			{
				TObjectPtr<UAnimStateNode> const state = Cast<UAnimStateNode>(stateNode);
				if (!IsValid(state) || state->GetStateName() != TEXT("GroundMovement"))
				{
					continue;
				}
				auto& ground = *state->BoundGraph;
				// 재실행 시 기존 주목 노드를 재사용한다.
				for (auto const& item : ground.Nodes)
				{
					TObjectPtr<UAnimGraphNode_BlendSpacePlayer> const player = Cast<UAnimGraphNode_BlendSpacePlayer>(item);
					if (IsValid(player) && player->Node.GetBlendSpace() == blend)
					{
						ConnectMovementPlayRate(ground, *player);
						FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(target);
						FKismetEditorUtilities::CompileBlueprint(target);
						return true;
					}
				}
				auto& sink = *state->GetPoseSinkPinInsideState();
				if (sink.LinkedTo.IsEmpty())
				{
					return false;
				}
				auto& previous = *sink.LinkedTo[0];
				sink.BreakAllPinLinks();
				auto const branch = AddTargetingNode<UAnimGraphNode_BlendListByBool>(ground);
				branch->NodePosX = -100;
				branch->FindPinChecked(TEXT("BlendTime_0"))->DefaultValue = TEXT("0.15");
				branch->FindPinChecked(TEXT("BlendTime_1"))->DefaultValue = TEXT("0.15");
				previous.MakeLinkTo(branch->FindPinChecked(TEXT("BlendPose_1")));
				branch->FindPinChecked(TEXT("Pose"))->MakeLinkTo(&sink);
				auto const player = AddTargetingNode<UAnimGraphNode_BlendSpacePlayer>(ground);
				player->Node.SetBlendSpace(blend);
				player->ReconstructNode();
				ConnectMovementPlayRate(ground, *player);
				player->NodePosX = -400;
				player->NodePosY = -200;
				player->FindPinChecked(TEXT("Pose"))->MakeLinkTo(branch->FindPinChecked(TEXT("BlendPose_0")));
				ConnectTargetingVariable(ground, TEXT("_targeting"), *branch->FindPinChecked(TEXT("bActiveValue")));
				ConnectTargetingVariable(ground, TEXT("_forwardSpeed"), *player->FindPinChecked(TEXT("X")));
				ConnectTargetingVariable(ground, TEXT("_rightSpeed"), *player->FindPinChecked(TEXT("Y")));
				FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(target);
				FKismetEditorUtilities::CompileBlueprint(target);
				return target->Status != BS_Error;
			}
		}
	}
	return false;
}
