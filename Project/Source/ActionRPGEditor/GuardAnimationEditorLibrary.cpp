#include "GuardAnimationEditorLibrary.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimSequence.h"
#include "Animation/BlendSpace.h"
#include "Animation/MirrorDataTable.h"
#include "Animation/Skeleton.h"
#include "AnimGraphNode_StateMachine.h"
#include "AnimGraphNode_Slot.h"
#include "AnimGraphNode_BlendSpacePlayer.h"
#include "AnimGraphNode_BlendListByBool.h"
#include "AnimGraphNode_SequenceEvaluator.h"
#include "AnimGraphNode_SequencePlayer.h"
#include "AnimGraphNode_LayeredBoneBlend.h"
#include "AnimGraphNode_Mirror.h"
#include "AnimStateNode.h"
#include "AnimationStateMachineGraph.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/PackageName.h"

namespace
{
	template<typename T> TObjectPtr<T> Node(UEdGraph& graph)
	{
		TObjectPtr<T> const node = NewObject<T>(&graph);
		graph.AddNode(node, false, false);
		node->CreateNewGuid();
		node->PostPlacedNewNode();
		node->AllocateDefaultPins();
		node->NodeComment = TEXT("가드 합성");
		return node;
	}
	template<typename T> TObjectPtr<T> Asset(FString const& path)
	{
		TObjectPtr<T> result = LoadObject<T>(nullptr, *path);
		if (!IsValid(result))
		{
			result = NewObject<T>(CreatePackage(*path), *FPackageName::GetLongPackageAssetName(path), RF_Public | RF_Standalone);
			FAssetRegistryModule::AssetCreated(result);
		}
		return result;
	}
	void Variable(UEdGraph& graph, FName const name, UEdGraphPin& pin)
	{
		auto const node = Node<UK2Node_VariableGet>(graph);
		node->VariableReference.SetSelfMember(name);
		node->ReconstructNode();
		node->FindPinChecked(name)->MakeLinkTo(&pin);
	}
}

bool UGuardAnimationEditorLibrary::ConfigureGuard(TSoftObjectPtr<UAnimBlueprint> blueprint, FString const& folder,
	TArray<TSoftObjectPtr<UAnimSequence>> const& clips)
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
	// 같은 슬롯을 보조 물리 앞뒤에서 두 번 평가하면 원래 이동 자세가 누락된다.
	for (auto const& graph : target->FunctionGraphs)
	{
		TArray<TObjectPtr<UAnimGraphNode_Slot>> slots;
		for (auto const& item : graph->Nodes)
		{
			TObjectPtr<UAnimGraphNode_Slot> const slot = Cast<UAnimGraphNode_Slot>(item);
			if (IsValid(slot) && slot->Node.SlotName == TEXT("DefaultSlot"))
			{
				slots.Add(slot);
			}
		}
		if (slots.Num() > 1)
		{
			for (auto const& slot : slots)
			{
				auto& input = *slot->FindPinChecked(TEXT("Source"));
				if (input.LinkedTo.Num() != 1 || input.LinkedTo[0]->GetOwningNode()->IsA<UAnimGraphNode_StateMachine>())
				{
					continue;
				}
				auto& source = *input.LinkedTo[0];
				auto& output = *slot->FindPinChecked(TEXT("Pose"));
				auto const consumers = output.LinkedTo;
				input.BreakAllPinLinks();
				output.BreakAllPinLinks();
				for (auto const& consumer : consumers)
				{
					source.MakeLinkTo(consumer);
				}
				FBlueprintEditorUtils::RemoveNode(target, slot, true);
			}
		}
	}
	// 진입, 유지, 전진, 횡이동, 기존 후진 순서다.
	auto const blend = Asset<UBlendSpace>(folder + TEXT("/BS_GuardLower"));
	blend->SetSkeleton(sequences[0]->GetSkeleton());
	for (int32 index = blend->GetNumberOfBlendSamples() - 1; index >= 0; --index)
	{
		blend->DeleteSample(index);
	}
	auto const& property = *FindFProperty<FStructProperty>(UBlendSpace::StaticClass(), TEXT("BlendParameters"));
	for (int32 axis = 0; axis < 2; ++axis)
	{
		auto& parameter = *property.ContainerPtrToValuePtr<FBlendParameter>(blend.Get(), axis);
		parameter.Min = axis == 0 ? -1 : 0;
		parameter.Max = 1;
		parameter.GridNum = 4;
	}
	blend->AddSample(sequences[1], FVector::ZeroVector);
	blend->AddSample(sequences[2], FVector(1, 0, 0));
	blend->AddSample(sequences[3], FVector(0, 1, 0));
	blend->AddSample(sequences[4], FVector(-1, 0, 0));
	blend->ValidateSampleData();
	blend->ResampleData();
	blend->MarkPackageDirty();
	auto const mirror = Asset<UMirrorDataTable>(folder + TEXT("/DT_GuardMirror"));
	mirror->RowStruct = FMirrorTableRow::StaticStruct();
	mirror->Skeleton = sequences[0]->GetSkeleton();
	mirror->MirrorAxis = EAxis::X;
	mirror->EmptyTable();
	auto const& skeleton = mirror->Skeleton->GetReferenceSkeleton();
	for (int32 index = 0; index < skeleton.GetNum(); ++index)
	{
		auto const name = skeleton.GetBoneName(index);
		auto const text = name.ToString();
		auto const other = text.StartsWith(TEXT("Left")) ? text.Replace(TEXT("Left"), TEXT("Right")) : text.Replace(TEXT("Right"), TEXT("Left"));
		if (skeleton.FindBoneIndex(*other) != INDEX_NONE)
		{
			mirror->AddRow(name, FMirrorTableRow(name, *other, EMirrorRowType::Bone, true));
		}
	}
	mirror->AddRow(TEXT("WaterFootLeft"), FMirrorTableRow(TEXT("WaterFootLeft"), TEXT("WaterFootRight"), EMirrorRowType::AnimationNotify, true));
	mirror->PostEditChange();
	mirror->MarkPackageDirty();
	for (auto const& graph : target->FunctionGraphs)
	{
		for (auto const& item : graph->Nodes)
		{
			TObjectPtr<UAnimGraphNode_StateMachine> const machine = Cast<UAnimGraphNode_StateMachine>(item);
			if (!IsValid(machine) || machine->EditorStateMachineGraph->GetFName() != TEXT("이동과 점프"))
			{
				continue;
			}
			for (auto const& stateItem : machine->EditorStateMachineGraph->Nodes)
			{
				TObjectPtr<UAnimStateNode> const state = Cast<UAnimStateNode>(stateItem);
				if (!IsValid(state) || state->GetStateName() != TEXT("GroundMovement"))
				{
					continue;
				}
				auto& ground = *state->BoundGraph;
				auto& sink = *state->GetPoseSinkPinInsideState();
				if (sink.LinkedTo.IsEmpty())
				{
					return false;
				}
				// 재실행으로 합성이 중복되지 않도록 기존 가드 분기를 찾는다.
				if (sink.LinkedTo[0]->GetOwningNode()->NodeComment == TEXT("가드 합성"))
				{
					auto& old = *sink.LinkedTo[0]->GetOwningNode();
					auto& input = *old.FindPinChecked(TEXT("BlendPose_1"));
					if (input.LinkedTo.Num() != 1)
					{
						return false;
					}
					auto& original = *input.LinkedTo[0];
					sink.BreakAllPinLinks();
					input.BreakAllPinLinks();
					original.MakeLinkTo(&sink);
					auto const nodes = ground.Nodes;
					for (auto const& node : nodes)
					{
						if (node->NodeComment == TEXT("가드 합성"))
						{
							FBlueprintEditorUtils::RemoveNode(target, node, true);
						}
					}
				}
				auto& previous = *sink.LinkedTo[0];
				sink.BreakAllPinLinks();
				auto const branch = Node<UAnimGraphNode_BlendListByBool>(ground);
				previous.MakeLinkTo(branch->FindPinChecked(TEXT("BlendPose_1")));
				branch->FindPinChecked(TEXT("Pose"))->MakeLinkTo(&sink);
				Variable(ground, TEXT("_guarding"), *branch->FindPinChecked(TEXT("bActiveValue")));
				branch->FindPinChecked(TEXT("BlendTime_0"))->DefaultValue = TEXT("0.12");
				branch->FindPinChecked(TEXT("BlendTime_1"))->DefaultValue = TEXT("0.18");
				auto const lower = Node<UAnimGraphNode_BlendSpacePlayer>(ground);
				lower->Node.SetBlendSpace(blend);
				for (auto& field : lower->ShowPinForProperties)
				{
					if (field.PropertyName == TEXT("PlayRate"))
					{
						field.bShowPin = true;
					}
				}
				lower->ReconstructNode();
				Variable(ground, TEXT("_guardForward"), *lower->FindPinChecked(TEXT("X")));
				Variable(ground, TEXT("_guardRight"), *lower->FindPinChecked(TEXT("Y")));
				Variable(ground, TEXT("_guardPlayRate"), *lower->FindPinChecked(TEXT("PlayRate")));
				auto const mirrored = Node<UAnimGraphNode_Mirror>(ground);
				mirrored->Node.SetMirrorDataTable(mirror);
				mirrored->Node.SetBlendTimeOnMirrorStateChange(.12F);
				mirrored->ReconstructNode();
				lower->FindPinChecked(TEXT("Pose"))->MakeLinkTo(mirrored->FindPinChecked(TEXT("Source")));
				Variable(ground, TEXT("_guardMirror"), *mirrored->FindPinChecked(TEXT("bMirror")));
				auto const entry = Node<UAnimGraphNode_SequenceEvaluator>(ground);
				entry->Node.SetSequence(sequences[0]);
				entry->ReconstructNode();
				Variable(ground, TEXT("_guardTime"), *entry->FindPinChecked(TEXT("ExplicitTime")));
				auto const idle = Node<UAnimGraphNode_SequencePlayer>(ground);
				idle->Node.SetSequence(sequences[1]);
				idle->ReconstructNode();
				auto const upper = Node<UAnimGraphNode_LayeredBoneBlend>(ground);
				// 기본 노드가 가진 첫 레이어를 사용한다.
				upper->Node.LayerSetup.SetNum(1);
				FBranchFilter filter;
				filter.BoneName = TEXT("Spine02");
				filter.BlendDepth = 1;
				upper->Node.LayerSetup[0].BranchFilters.Add(filter);
				upper->Node.bMeshSpaceRotationBlend = true;
				upper->ReconstructNode();
				mirrored->FindPinChecked(TEXT("Pose"))->MakeLinkTo(upper->FindPinChecked(TEXT("BasePose")));
				idle->FindPinChecked(TEXT("Pose"))->MakeLinkTo(upper->FindPinChecked(TEXT("BlendPoses_0")));
				auto const phase = Node<UAnimGraphNode_BlendListByBool>(ground);
				Variable(ground, TEXT("_guardHolding"), *phase->FindPinChecked(TEXT("bActiveValue")));
				entry->FindPinChecked(TEXT("Pose"))->MakeLinkTo(phase->FindPinChecked(TEXT("BlendPose_1")));
				upper->FindPinChecked(TEXT("Pose"))->MakeLinkTo(phase->FindPinChecked(TEXT("BlendPose_0")));
				phase->FindPinChecked(TEXT("Pose"))->MakeLinkTo(branch->FindPinChecked(TEXT("BlendPose_0")));
				UE_LOG(LogTemp, Display, TEXT("가드 그래프 진입=%s 유지=%s 하체=%s 레이어=%d 가중치=%g 뼈=%s"), *GetNameSafe(entry->Node.GetSequence()), *GetNameSafe(idle->Node.GetSequence()), *GetNameSafe(lower->Node.GetBlendSpace()), upper->Node.BlendPoses.Num(), upper->Node.BlendWeights[0], *upper->Node.LayerSetup[0].BranchFilters[0].BoneName.ToString());
				FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(target);
				FKismetEditorUtilities::CompileBlueprint(target);
				target->MarkPackageDirty();
				return target->Status != BS_Error;
			}
		}
	}
	return false;
}
