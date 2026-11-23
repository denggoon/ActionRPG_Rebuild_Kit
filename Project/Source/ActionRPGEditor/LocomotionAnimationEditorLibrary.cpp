#include "LocomotionAnimationEditorLibrary.h"
#include "CharacterCombatEditorLibrary.h"

#include "Animation/AnimBlueprint.h"
#include "Animation/AnimSequence.h"
#include "Animation/BlendSpace1D.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "Animation/Skeleton.h"
#include "AnimationStateMachineGraph.h"
#include "AnimGraphNode_BlendSpacePlayer.h"
#include "AnimGraphNode_Inertialization.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_SequencePlayer.h"
#include "AnimGraphNode_StateMachine.h"
#include "AnimGraphNode_TransitionResult.h"
#include "AnimStateEntryNode.h"
#include "AnimStateNode.h"
#include "AnimStateTransitionNode.h"
#include "AssetToolsModule.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/SkeletalMesh.h"
#include "Factories/AnimBlueprintFactory.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"

namespace
{
	template <typename T>
	TObjectPtr<T> AddNode(UEdGraph& graph, int32 const x, int32 const y)
	{
		TObjectPtr<T> const node = NewObject<T>(&graph, NAME_None, RF_Transactional);
		graph.AddNode(node, false, false);
		node->CreateNewGuid();
		node->PostPlacedNewNode();
		node->AllocateDefaultPins();
		node->NodePosX = x;
		node->NodePosY = y;
		return node;
	}

	TObjectPtr<UK2Node_VariableGet> AddVariable(UEdGraph& graph, FName const name)
	{
		auto const node = AddNode<UK2Node_VariableGet>(graph, -350, 0);
		node->VariableReference.SetSelfMember(name);
		node->ReconstructNode();
		return node;
	}

	TObjectPtr<UAnimStateNode> AddState(UAnimationStateMachineGraph& graph, FName const name,
		int32 const x, int32 const y)
	{
		auto const state = AddNode<UAnimStateNode>(graph, x, y);
		FBlueprintEditorUtils::RenameGraph(state->BoundGraph, name.ToString());
		state->bAlwaysResetOnEntry = true;
		return state;
	}

	void AddSequence(UAnimStateNode& state, UAnimSequence& clip, bool const looping)
	{
		auto const player = AddNode<UAnimGraphNode_SequencePlayer>(*state.BoundGraph, -300, 0);
		player->Node.SetSequence(&clip);
		player->Node.SetLoopAnimation(looping);
		player->ReconstructNode();
		player->FindPinChecked(TEXT("Pose"))->MakeLinkTo(state.GetPoseSinkPinInsideState());
	}

	void AddTransition(UAnimationStateMachineGraph& graph, UAnimStateNode& from, UAnimStateNode& to,
		FName const condition, float const duration, int32 const priority = 1)
	{
		auto const transition = AddNode<UAnimStateTransitionNode>(graph,
			(from.NodePosX + to.NodePosX) / 2, (from.NodePosY + to.NodePosY) / 2);
		transition->CreateConnections(&from, &to);
		transition->CrossfadeDuration = duration;
		transition->BlendMode = EAlphaBlendOption::Cubic;
		transition->PriorityOrder = priority;
		transition->MinTimeBeforeReentry = 0.0F;
		transition->bAutomaticRuleBasedOnSequencePlayerInState = condition.IsNone();
		for (auto const& item : transition->BoundGraph->Nodes)
		{
			if (TObjectPtr<UAnimGraphNode_TransitionResult> const result = Cast<UAnimGraphNode_TransitionResult>(item); IsValid(result))
			{
				if (condition.IsNone())
				{
					result->FindPinChecked(TEXT("bCanEnterTransition"))->DefaultValue = TEXT("true");
				}
				else
				{
					auto const getter = AddVariable(*transition->BoundGraph, condition);
					getter->FindPinChecked(condition)->MakeLinkTo(result->FindPinChecked(TEXT("bCanEnterTransition")));
				}
				break;
			}
		}
	}
}

bool ULocomotionAnimationEditorLibrary::ConfigureIdleReturnTransitions(TSoftObjectPtr<UAnimBlueprint> const blueprint)
{
	TObjectPtr<UAnimBlueprint> const target = blueprint.LoadSynchronous();
	if (!IsValid(target))
	{
		return false;
	}
	bool changed = false;
	for (auto const& graph : target->FunctionGraphs)
	{
		for (auto const& item : graph->Nodes)
		{
			TObjectPtr<UAnimGraphNode_StateMachine> const machine = Cast<UAnimGraphNode_StateMachine>(item);
			if (!IsValid(machine))
			{
				continue;
			}
			for (auto const& node : machine->EditorStateMachineGraph->Nodes)
			{
				TObjectPtr<UAnimStateTransitionNode> const transition = Cast<UAnimStateTransitionNode>(node);
				TObjectPtr<UAnimStateNode> const previous = IsValid(transition) ? Cast<UAnimStateNode>(transition->GetPreviousState()) : nullptr;
				TObjectPtr<UAnimStateNode> const next = IsValid(transition) ? Cast<UAnimStateNode>(transition->GetNextState()) : nullptr;
				if (IsValid(transition) && IsValid(previous) && IsValid(next) && transition->bAutomaticRuleBasedOnSequencePlayerInState
					&& previous->BoundGraph->GetFName() == TEXT("Landing")
					&& next->BoundGraph->GetFName() == TEXT("GroundMovement"))
				{
					transition->CrossfadeDuration = 0.30F;
					transition->BlendMode = EAlphaBlendOption::Cubic;
					changed = true;
				}
			}
		}
	}
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(target);
	FKismetEditorUtilities::CompileBlueprint(target);
	target->MarkPackageDirty();
	return changed && target->Status != BS_Error;
}

bool ULocomotionAnimationEditorLibrary::EnsureLandingMovementTransition(TSoftObjectPtr<UAnimBlueprint> const blueprint)
{
	TObjectPtr<UAnimBlueprint> const target = blueprint.LoadSynchronous();
	if (!IsValid(target) || !FindFProperty<FBoolProperty>(target->ParentClass, TEXT("_resumeGroundMovement")))
	{
		return false;
	}
	for (auto const& graph : target->FunctionGraphs)
	{
		for (auto const& node : graph->Nodes)
		{
			TObjectPtr<UAnimGraphNode_StateMachine> const machine = Cast<UAnimGraphNode_StateMachine>(node);
			if (!IsValid(machine) || machine->EditorStateMachineGraph->GetFName() != TEXT("이동과 점프"))
			{
				continue;
			}
			auto& states = *machine->EditorStateMachineGraph;
			TObjectPtr<UAnimStateNode> landing;
			TObjectPtr<UAnimStateNode> ground;
			for (auto const& item : states.Nodes)
			{
				TObjectPtr<UAnimStateNode> const state = Cast<UAnimStateNode>(item);
				if (IsValid(state))
				{
					if (state->BoundGraph->GetFName() == TEXT("Landing"))
					{
						landing = state;
					}
					else if (state->BoundGraph->GetFName() == TEXT("GroundMovement"))
					{
						ground = state;
					}
				}
			}
			if (!IsValid(landing) || !IsValid(ground))
			{
				return false;
			}
			bool exists = false;
			for (auto const& item : states.Nodes)
			{
				TObjectPtr<UAnimStateTransitionNode> const transition = Cast<UAnimStateTransitionNode>(item);
				if (!IsValid(transition) || transition->GetPreviousState() != landing || transition->GetNextState() != ground)
				{
					continue;
				}
				if (transition->bAutomaticRuleBasedOnSequencePlayerInState)
				{
					transition->PriorityOrder = 3;
				}
				for (auto const& rule : transition->BoundGraph->Nodes)
				{
					TObjectPtr<UK2Node_VariableGet> const getter = Cast<UK2Node_VariableGet>(rule);
					if (IsValid(getter) && getter->VariableReference.GetMemberName() == TEXT("_resumeGroundMovement"))
					{
						exists = true;
						transition->PriorityOrder = 2;
						transition->CrossfadeDuration = 0.08F;
					}
				}
			}
			if (!exists)
			{
				AddTransition(states, *landing, *ground, TEXT("_resumeGroundMovement"), 0.08F, 2);
			}
			FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(target);
			FKismetEditorUtilities::CompileBlueprint(target);
			target->MarkPackageDirty();
			return target->Status != BS_Error;
		}
	}
	return false;
}

bool ULocomotionAnimationEditorLibrary::EnsureInertializationNode(TSoftObjectPtr<UAnimBlueprint> blueprint)
{
	TObjectPtr<UAnimBlueprint> const target = blueprint.LoadSynchronous();
	if (!IsValid(target))
	{
		return false;
	}
	for (auto const& graph : target->FunctionGraphs)
	{
		if (graph->GetFName() != TEXT("AnimGraph"))
		{
			continue;
		}
		for (auto const& node : graph->Nodes)
		{
			TObjectPtr<UAnimGraphNode_Root> const root = Cast<UAnimGraphNode_Root>(node);
			if (!IsValid(root))
			{
				continue;
			}
			auto& output = *root->FindPinChecked(TEXT("Result"));
			if (output.LinkedTo.Num() != 1)
			{
				return false;
			}
			auto& source = *output.LinkedTo[0];
			if (!source.GetOwningNode()->IsA<UAnimGraphNode_Inertialization>())
			{
				// 2단 점프처럼 활성 상태로 재진입할 때 발생하는 관성 블렌딩 요청을 처리한다.
				auto const inertialization = AddNode<UAnimGraphNode_Inertialization>(*graph,
					root->NodePosX - 230, root->NodePosY);
				source.BreakLinkTo(&output);
				source.MakeLinkTo(inertialization->FindPinChecked(TEXT("Source")));
				inertialization->FindPinChecked(TEXT("Pose"))->MakeLinkTo(&output);
				FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(target);
			}
			FKismetEditorUtilities::CompileBlueprint(target);
			target->MarkPackageDirty();
			return target->Status != BS_Error;
		}
	}
	return false;
}

bool ULocomotionAnimationEditorLibrary::BuildLocomotionBlueprint(FString const& folder,
	TSoftObjectPtr<USkeletalMesh> mesh, TArray<TSoftObjectPtr<UAnimSequence>> const& clips,
	FLocomotionBlueprintSettings const& settings)
{
	TObjectPtr<USkeletalMesh> const target = mesh.LoadSynchronous();
	if (!IsValid(target) || clips.Num() != 6 || !settings._parentClass ||
		settings._blueprintName.IsEmpty() || settings._blendSpaceName.IsEmpty() ||
		settings._walkSpeed <= 0.0F || settings._runSpeed <= settings._walkSpeed)
	{
		return false;
	}
	for (auto const name : {TEXT("_speed"), TEXT("_movementPlayRate")})
	{
		if (!FindFProperty<FFloatProperty>(settings._parentClass, name))
		{
			return false;
		}
	}
	for (auto const name : {TEXT("_jumpTriggered"), TEXT("_inAir"), TEXT("_grounded")})
	{
		if (!FindFProperty<FBoolProperty>(settings._parentClass, name))
		{
			return false;
		}
	}
	TArray<TObjectPtr<UAnimSequence>> sequences;
	for (auto const& clip : clips)
	{
		TObjectPtr<UAnimSequence> const sequence = clip.LoadSynchronous();
		if (!IsValid(sequence) || sequence->GetSkeleton() != target->GetSkeleton())
		{
			return false;
		}
		sequences.Add(sequence);
	}
	TObjectPtr<UAnimBlueprint> blueprint = LoadObject<UAnimBlueprint>(nullptr, *(folder / settings._blueprintName));
	if (IsValid(blueprint) && (blueprint->ParentClass != settings._parentClass || blueprint->TargetSkeleton != target->GetSkeleton()))
	{
		return false;
	}

	auto& assets = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get();
	TObjectPtr<UBlendSpace1D> blend = LoadObject<UBlendSpace1D>(nullptr, *(folder / settings._blendSpaceName));
	if (!IsValid(blend))
	{
		blend = NewObject<UBlendSpace1D>(CreatePackage(*(folder / settings._blendSpaceName)),
			*settings._blendSpaceName, RF_Public | RF_Standalone);
	}
	else if (blend->GetSkeleton() != target->GetSkeleton())
	{
		return false;
	}
	for (int32 index = blend->GetNumberOfBlendSamples() - 1; index >= 0; --index)
	{
		blend->DeleteSample(index);
	}
	blend->SetSkeleton(target->GetSkeleton());
	auto& parameter = *FindFProperty<FStructProperty>(UBlendSpace::StaticClass(), TEXT("BlendParameters"))
		->ContainerPtrToValuePtr<FBlendParameter>(blend.Get());
	parameter.DisplayName = TEXT("이동 속도");
	parameter.Min = 0.0F;
	parameter.Max = settings._runSpeed;
	parameter.GridNum = 9;
	// 지상 이동 속도에 따라 Idle, Walk, Run을 부드럽게 섞는다.
	blend->AddSample(sequences[0], FVector(0.0F, 0.0F, 0.0F));
	blend->AddSample(sequences[1], FVector(settings._walkSpeed, 0.0F, 0.0F));
	blend->AddSample(sequences[2], FVector(settings._runSpeed, 0.0F, 0.0F));
	blend->ValidateSampleData();
	blend->ResampleData();
	FAssetRegistryModule::AssetCreated(blend);
	blend->MarkPackageDirty();

	TObjectPtr<UAnimBlueprintFactory> const factory = NewObject<UAnimBlueprintFactory>();
	factory->ParentClass = settings._parentClass;
	factory->TargetSkeleton = target->GetSkeleton();
	factory->PreviewSkeletalMesh = target;
	if (!IsValid(blueprint))
	{
		blueprint = CastChecked<UAnimBlueprint>(assets.CreateAsset(
			*settings._blueprintName, folder, UAnimBlueprint::StaticClass(), factory));
	}
	TObjectPtr<UEdGraph> animGraph;
	for (auto const& graph : blueprint->FunctionGraphs)
	{
		if (graph->GetFName() == TEXT("AnimGraph"))
		{
			animGraph = graph;
		}
	}
	check(animGraph);
	auto const previousNodes = animGraph->Nodes;
	for (auto const& node : previousNodes)
	{
		if (!node->IsA<UAnimGraphNode_Root>())
		{
			FBlueprintEditorUtils::RemoveNode(blueprint, node, true);
		}
	}
	auto const machine = AddNode<UAnimGraphNode_StateMachine>(*animGraph, -300, 0);
	machine->Node.MaxTransitionsPerFrame = 1;
	machine->Node.bSkipFirstUpdateTransition = false;
	FBlueprintEditorUtils::RenameGraph(machine->EditorStateMachineGraph, TEXT("이동과 점프"));
	for (auto const& node : animGraph->Nodes)
	{
		if (TObjectPtr<UAnimGraphNode_Root> const result = Cast<UAnimGraphNode_Root>(node); IsValid(result))
		{
			machine->FindPinChecked(TEXT("Pose"))->MakeLinkTo(result->FindPinChecked(TEXT("Result")));
		}
	}
	auto& graph = *machine->EditorStateMachineGraph;
	auto const ground = AddState(graph, TEXT("GroundMovement"), 0, 0);
	auto const jump = AddState(graph, TEXT("JumpStart"), 300, -150);
	auto const fall = AddState(graph, TEXT("Fall"), 600, 0);
	auto const land = AddState(graph, TEXT("Landing"), 300, 180);
	graph.EntryNode->GetOutputPin()->MakeLinkTo(ground->GetInputPin());
	auto const movement = AddNode<UAnimGraphNode_BlendSpacePlayer>(*ground->BoundGraph, -300, 0);
	movement->Node.SetBlendSpace(blend);
	for (auto& pin : movement->ShowPinForProperties)
	{
		if (pin.PropertyName == TEXT("PlayRate"))
		{
			pin.bShowPin = true;
		}
	}
	movement->ReconstructNode();
	movement->FindPinChecked(TEXT("Pose"))->MakeLinkTo(ground->GetPoseSinkPinInsideState());
	auto const speed = AddVariable(*ground->BoundGraph, TEXT("_speed"));
	speed->FindPinChecked(TEXT("_speed"))->MakeLinkTo(movement->FindPinChecked(TEXT("X")));
	auto const rate = AddVariable(*ground->BoundGraph, TEXT("_movementPlayRate"));
	rate->NodePosY = 160;
	rate->FindPinChecked(TEXT("_movementPlayRate"))->MakeLinkTo(movement->FindPinChecked(TEXT("PlayRate")));
	AddSequence(*jump, *sequences[3], false);
	AddSequence(*fall, *sequences[4], true);
	AddSequence(*land, *sequences[5], false);
	AddTransition(graph, *ground, *jump, TEXT("_jumpTriggered"), 0.08F, 0);
	AddTransition(graph, *ground, *fall, TEXT("_inAir"), 0.12F, 1);
	AddTransition(graph, *jump, *jump, TEXT("_jumpTriggered"), 0.06F, 0);
	AddTransition(graph, *jump, *land, TEXT("_grounded"), 0.08F, 1);
	AddTransition(graph, *jump, *fall, NAME_None, 0.1F, 2);
	AddTransition(graph, *fall, *jump, TEXT("_jumpTriggered"), 0.06F, 0);
	AddTransition(graph, *fall, *land, TEXT("_grounded"), 0.08F, 1);
	AddTransition(graph, *land, *jump, TEXT("_jumpTriggered"), 0.08F, 0);
	AddTransition(graph, *land, *fall, TEXT("_inAir"), 0.1F, 1);
	AddTransition(graph, *land, *ground, TEXT("_resumeGroundMovement"), 0.08F, 2);
	AddTransition(graph, *land, *ground, NAME_None, 0.30F, 3);
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(blueprint);
	return UCharacterCombatEditorLibrary::EnsureAttackSlot(TSoftObjectPtr<UAnimBlueprint>(blueprint.Get()));
}

bool ULocomotionAnimationEditorLibrary::BakeInPlaceClip(TSoftObjectPtr<UAnimSequence> source,
	FString const& path, float const startTime, float const endTime, float const playbackRate,
	bool const airbornePose, bool const clampRootHeight)
{
	TObjectPtr<UAnimSequence> const original = source.LoadSynchronous();
	if (!IsValid(original) || playbackRate <= 0.0F || startTime < 0.0F || endTime < startTime ||
		endTime > original->GetPlayLength() + 0.001F)
	{
		return false;
	}
	auto const name = FPackageName::GetLongPackageAssetName(path);
	// 기존 에셋을 먼저 로드해 저장 과정에서 이전 데이터가 덮어쓰지 않도록 한다.
	TObjectPtr<UAnimSequence> result = LoadObject<UAnimSequence>(nullptr, *path);
	if (!IsValid(result))
	{
		result = NewObject<UAnimSequence>(CreatePackage(*path), *name, RF_Public | RF_Standalone);
	}
	result->SetSkeleton(original->GetSkeleton());
	// 베이크 후에도 리타깃 보정이 유지되도록 원본 메시의 기준 자세를 복사한다.
	result->RetargetSource = original->RetargetSource;
	result->SetRetargetSourceAsset(original->GetRetargetSourceAsset().LoadSynchronous());
	result->RetargetSourceAssetReferencePose = original->RetargetSourceAssetReferencePose;
	auto& controller = result->GetController();
	controller.InitializeModel();
	controller.OpenBracket(FText::FromString(TEXT("게임 물리에 맞춘 제자리 모션 베이크")), false);
	controller.SetFrameRate(FFrameRate(60, 1), false);
	auto const frames = FMath::Max(1, FMath::RoundToInt((endTime - startTime) / playbackRate * 60.0F));
	controller.SetNumberOfFrames(FFrameNumber(frames), false);
	auto const& skeleton = original->GetSkeleton()->GetReferenceSkeleton();
	FTransform baseline;
	original->GetBoneTransform(baseline, FSkeletonPoseBoneIndex(0), FAnimExtractContext(0.0), true);
	TArray<FName> trackNames;
	original->GetDataModel()->GetBoneTrackNames(trackNames);
	TArray<FName> existingTrackNames;
	result->GetDataModel()->GetBoneTrackNames(existingTrackNames);
	for (auto const nameOfBone : trackNames)
	{
		auto const boneIndex = skeleton.FindBoneIndex(nameOfBone);
		TArray<FVector3f> positions;
		TArray<FQuat4f> rotations;
		TArray<FVector3f> scales;
		for (int32 index = 0; index <= frames; ++index)
		{
			auto const time = FMath::Lerp(startTime, endTime, static_cast<float>(index) / frames);
			FTransform transform;
			original->GetBoneTransform(transform, FSkeletonPoseBoneIndex(boneIndex), FAnimExtractContext(time), true);
			if (boneIndex == 0)
			{
				auto translation = transform.GetTranslation();
				translation.X = 0.0;
				translation.Y = 0.0;
				// 공중 상승은 CharacterMovement가 담당하며 착지의 무릎 굽힘은 보존한다.
				if (airbornePose)
				{
					translation.Z = baseline.GetTranslation().Z;
				}
				else if (clampRootHeight)
				{
					translation.Z = FMath::Min(translation.Z, baseline.GetTranslation().Z);
				}
				transform.SetTranslation(translation);
			}
			positions.Add(FVector3f(transform.GetTranslation()));
			rotations.Add(FQuat4f(transform.GetRotation()));
			scales.Add(FVector3f(transform.GetScale3D()));
		}
		if (!existingTrackNames.Contains(nameOfBone))
		{
			controller.AddBoneCurve(nameOfBone, false);
		}
		controller.SetBoneTrackKeys(nameOfBone, positions, rotations, scales, false);
	}
	controller.NotifyPopulated();
	controller.CloseBracket(false);
	result->RateScale = 1.0F;
	result->bEnableRootMotion = false;
	result->bForceRootLock = false;
	FAssetRegistryModule::AssetCreated(result);
	result->MarkPackageDirty();
	return true;
}


