#include "CharacterCombatEditorLibrary.h"
#include "LocomotionAnimationEditorLibrary.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimBlueprint.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_Slot.h"
#include "AnimGraphNode_Inertialization.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "GameFramework/Character.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"

bool UCharacterCombatEditorLibrary::SpawnMovementObstacleForVerification(TSoftObjectPtr<ACharacter> character)
{
	TObjectPtr<ACharacter> const target = character.LoadSynchronous();
	if (!IsValid(target) || target->GetWorld()->WorldType != EWorldType::PIE)
	{
		return false;
	}
	FActorSpawnParameters parameters;
	parameters.Name = TEXT("CombatVerificationObstacle");
	parameters.ObjectFlags = RF_Transient;
	auto const position = target->GetActorLocation() + target->GetActorForwardVector() * 90.0F;
	TObjectPtr<AStaticMeshActor> const obstacle = target->GetWorld()->SpawnActor<AStaticMeshActor>(position, target->GetActorRotation(), parameters);
	if (!IsValid(obstacle))
	{
		return false;
	}
	auto& component = *obstacle->GetStaticMeshComponent();
	component.SetMobility(EComponentMobility::Movable);
	TObjectPtr<UStaticMesh> const cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	component.SetStaticMesh(cube);
	component.SetCollisionProfileName(TEXT("BlockAll"));
	obstacle->SetActorScale3D(FVector(0.4F, 4.0F, 3.0F));
	return true;
}

TSoftObjectPtr<UAnimMontage> UCharacterCombatEditorLibrary::BuildAttackMontage(TSoftObjectPtr<UAnimSequence> clip, FString const& path)
{
	TObjectPtr<UAnimSequence> const sequence = clip.LoadSynchronous();
	if (!IsValid(sequence) || sequence->GetPlayLength() <= 0.0F)
	{
		return {};
	}
	TObjectPtr<UAnimMontage> montage = LoadObject<UAnimMontage>(nullptr, *path);
	if (!IsValid(montage))
	{
		montage = NewObject<UAnimMontage>(CreatePackage(*path), *FPackageName::GetLongPackageAssetName(path), RF_Public | RF_Standalone);
		FAssetRegistryModule::AssetCreated(montage);
	}
	montage->SetSkeleton(sequence->GetSkeleton());
	montage->SlotAnimTracks.Reset();
	auto& track = montage->AddSlot(TEXT("DefaultSlot"));
	FAnimSegment segment;
	segment.SetAnimReference(sequence);
	segment.AnimStartTime = 0.0F;
	segment.AnimEndTime = sequence->GetPlayLength();
	segment.AnimPlayRate = 1.0F;
	segment.LoopingCount = 1;
	segment.StartPos = 0.0F;
	track.AnimTrack.AnimSegments.Add(segment);
	montage->SetCompositeLength(sequence->GetPlayLength());
	montage->CompositeSections.Reset();
	montage->AddAnimCompositeSection(TEXT("Attack"), 0.0F);
	montage->BlendIn.SetBlendTime(0.08F);
	montage->BlendOut.SetBlendTime(0.12F);
	montage->bEnableAutoBlendOut = false;
	montage->PostEditChange();
	montage->MarkPackageDirty();
	return TSoftObjectPtr<UAnimMontage>(montage.Get());
}

bool UCharacterCombatEditorLibrary::EnsureAttackSlot(TSoftObjectPtr<UAnimBlueprint> blueprint)
{
	TObjectPtr<UAnimBlueprint> const existing = blueprint.LoadSynchronous();
	if (IsValid(existing))
	{
		for (auto const& graph : existing->FunctionGraphs)
		{
			for (auto const& item : graph->Nodes)
			{
				TObjectPtr<UAnimGraphNode_Slot> const slot = Cast<UAnimGraphNode_Slot>(item);
				if (IsValid(slot) && slot->Node.SlotName == TEXT("DefaultSlot"))
				{
					return true;
				}
			}
		}
	}

	if (!ULocomotionAnimationEditorLibrary::EnsureInertializationNode(blueprint))
	{
		return false;
	}
	TObjectPtr<UAnimBlueprint> const target = blueprint.LoadSynchronous();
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
			auto& result = *root->FindPinChecked(TEXT("Result"));
			auto& inertial = *result.LinkedTo[0]->GetOwningNode();
			auto& input = *inertial.FindPinChecked(TEXT("Source"));
			if (input.LinkedTo.Num() != 1)
			{
				return false;
			}
			auto& source = *input.LinkedTo[0];
			if (!source.GetOwningNode()->IsA<UAnimGraphNode_Slot>())
			{
				TObjectPtr<UAnimGraphNode_Slot> const slot = NewObject<UAnimGraphNode_Slot>(graph, NAME_None, RF_Transactional);
				graph->AddNode(slot, false, false);
				slot->CreateNewGuid();
				slot->PostPlacedNewNode();
				slot->Node.SlotName = TEXT("DefaultSlot");
				slot->AllocateDefaultPins();
				slot->NodePosX = inertial.NodePosX - 230;
				slot->NodePosY = inertial.NodePosY;
				source.BreakLinkTo(&input);
				source.MakeLinkTo(slot->FindPinChecked(TEXT("Source")));
				slot->FindPinChecked(TEXT("Pose"))->MakeLinkTo(&input);
				FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(target);
			}
			FKismetEditorUtilities::CompileBlueprint(target);
			target->MarkPackageDirty();
			return target->Status != BS_Error;
		}
	}
	return false;
}
