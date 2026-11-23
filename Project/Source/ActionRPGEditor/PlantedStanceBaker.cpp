#include "LocomotionAnimationEditorLibrary.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "AnimGraphNode_BlendSpacePlayer.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "TwoBoneIK.h"

bool ULocomotionAnimationEditorLibrary::MirrorIdleArm(TSoftObjectPtr<UAnimSequence> const clip)
{
	TObjectPtr<UAnimSequence> const sequence = clip.LoadSynchronous();
	if (!IsValid(sequence) || !IsValid(sequence->GetSkeleton()))
	{
		return false;
	}
	auto const& skeleton = sequence->GetSkeleton()->GetReferenceSkeleton();
	auto const& reference = skeleton.GetRefBonePose();
	auto const frames = sequence->GetDataModel()->GetNumberOfFrames();
	if (frames < 1)
	{
		return false;
	}
	TArray<FTransform> referenceWorld;
	TArray<int32> targets;
	TArray<int32> sources;
	for (int32 bone = 0; bone < skeleton.GetNum(); ++bone)
	{
		auto const parent = skeleton.GetParentIndex(bone);
		referenceWorld.Add(parent == INDEX_NONE ? reference[bone] : reference[bone] * referenceWorld[parent]);
		auto const name = skeleton.GetBoneName(bone).ToString();
		if (name.StartsWith(TEXT("LeftArm")) || name.StartsWith(TEXT("LeftForeArm")) || name.StartsWith(TEXT("LeftHand")))
		{
			auto const source = skeleton.FindBoneIndex(FName(*(TEXT("Right") + name.Mid(4))));
			if (source != INDEX_NONE)
			{
				targets.Add(bone);
				sources.Add(source);
			}
		}
	}
	TArray<FName> trackNames;
	sequence->GetDataModel()->GetBoneTrackNames(trackNames);
	TArray<TArray<FTransform>> keys;
	keys.SetNum(targets.Num());
	for (int32 frame = 0; frame <= frames; ++frame)
	{
		auto const time = sequence->GetPlayLength() * static_cast<double>(frame) / frames;
		TArray<FTransform> local;
		TArray<FTransform> original;
		for (int32 bone = 0; bone < skeleton.GetNum(); ++bone)
		{
			auto transform = reference[bone];
			if (trackNames.Contains(skeleton.GetBoneName(bone)))
			{
				sequence->GetBoneTransform(transform, FSkeletonPoseBoneIndex(bone), FAnimExtractContext(time), true);
			}
			local.Add(transform);
			auto const parent = skeleton.GetParentIndex(bone);
			original.Add(parent == INDEX_NONE ? transform : transform * original[parent]);
		}
		auto world = original;
		for (int32 index = 0; index < targets.Num(); ++index)
		{
			auto const bone = targets[index];
			auto const source = sources[index];
			auto const parent = skeleton.GetParentIndex(bone);
			auto const delta = original[source].GetRotation() * referenceWorld[source].GetRotation().Inverse();
			auto rotation = FQuat(delta.X, -delta.Y, -delta.Z, delta.W) * referenceWorld[bone].GetRotation();
			if (skeleton.GetBoneName(bone) == TEXT("LeftArm") || skeleton.GetBoneName(bone) == TEXT("LeftForeArm"))
			{
				auto const child = skeleton.FindBoneIndex(skeleton.GetBoneName(bone) == TEXT("LeftArm") ? TEXT("LeftForeArm") : TEXT("LeftHand"));
				auto const sourceChild = skeleton.FindBoneIndex(skeleton.GetBoneName(bone) == TEXT("LeftArm") ? TEXT("RightForeArm") : TEXT("RightHand"));
				auto direction = original[sourceChild].GetLocation() - original[source].GetLocation();
				direction.X = -direction.X;
				rotation = FQuat::FindBetweenNormals(rotation.RotateVector(local[child].GetLocation()).GetSafeNormal(), direction.GetSafeNormal()) * rotation;
			}
			local[bone].SetRotation((world[parent].GetRotation().Inverse() * rotation).GetNormalized());
			// 부모 관절의 변경을 손가락까지 전달하고 뼈 길이와 위치 키는 유지한다.
			for (int32 current = bone; current < skeleton.GetNum(); ++current)
			{
				auto const ancestor = skeleton.GetParentIndex(current);
				world[current] = ancestor == INDEX_NONE ? local[current] : local[current] * world[ancestor];
			}
			keys[index].Add(local[bone]);
		}
	}
	auto& controller = sequence->GetController();
	controller.OpenBracket(FText::FromString(TEXT("오른팔을 기준으로 왼팔 대칭 정렬")), false);
	for (int32 index = 0; index < targets.Num(); ++index)
	{
		TArray<FVector3f> positions;
		TArray<FQuat4f> rotations;
		TArray<FVector3f> scales;
		for (auto const& transform : keys[index])
		{
			positions.Add(FVector3f(transform.GetTranslation()));
			rotations.Add(FQuat4f(transform.GetRotation()));
			scales.Add(FVector3f(transform.GetScale3D()));
		}
		auto const name = skeleton.GetBoneName(targets[index]);
		controller.AddBoneCurve(name, false);
		controller.SetBoneTrackKeys(name, positions, rotations, scales, false);
	}
	controller.NotifyPopulated();
	controller.CloseBracket(false);
	sequence->MarkPackageDirty();
	return targets.Num() >= 3;
}

bool ULocomotionAnimationEditorLibrary::BakeUprightIdle(TSoftObjectPtr<UAnimSequence> const clip)
{
	TObjectPtr<UAnimSequence> const sequence = clip.LoadSynchronous();
	if (!IsValid(sequence) || !IsValid(sequence->GetSkeleton()))
	{
		return false;
	}
	auto const& skeleton = sequence->GetSkeleton()->GetReferenceSkeleton();
	auto const frames = sequence->GetDataModel()->GetNumberOfFrames();
	auto& controller = sequence->GetController();
	controller.OpenBracket(FText::FromString(TEXT("중립 척추와 어깨를 기준으로 대기 자세 정렬")), false);
	for (auto const name : {TEXT("Spine02"), TEXT("Spine01"), TEXT("Spine"), TEXT("LeftShoulder"), TEXT("RightShoulder")})
	{
		auto const bone = skeleton.FindBoneIndex(name);
		if (bone == INDEX_NONE)
		{
			controller.CloseBracket(false);
			return false;
		}
		auto const& reference = skeleton.GetRefBonePose()[bone];
		FTransform baseline;
		sequence->GetBoneTransform(baseline, FSkeletonPoseBoneIndex(bone), FAnimExtractContext(0.0), true);
		TArray<FVector3f> positions;
		TArray<FQuat4f> rotations;
		TArray<FVector3f> scales;
		for (int32 frame = 0; frame <= frames; ++frame)
		{
			FTransform local;
			sequence->GetBoneTransform(local, FSkeletonPoseBoneIndex(bone),
				FAnimExtractContext(sequence->GetPlayLength() * static_cast<double>(frame) / frames), true);
			// 한쪽으로 치우친 기본 자세는 제거하고 작은 호흡 변화만 남긴다.
			auto const delta = (local.GetRotation() * baseline.GetRotation().Inverse()).GetNormalized();
			rotations.Add(FQuat4f((FQuat::Slerp(FQuat::Identity, delta, 0.25) * reference.GetRotation()).GetNormalized()));
			positions.Add(FVector3f(reference.GetTranslation() + (local.GetTranslation() - baseline.GetTranslation()) * 0.25));
			scales.Add(FVector3f(local.GetScale3D()));
		}
		controller.SetBoneTrackKeys(name, positions, rotations, scales, false);
	}
	controller.NotifyPopulated();
	controller.CloseBracket(false);
	sequence->MarkPackageDirty();
	return true;
}

bool ULocomotionAnimationEditorLibrary::MatchIdleBoundaries(TSoftObjectPtr<UAnimSequence> const clip,
	TSoftObjectPtr<UAnimSequence> const idle, bool const blendIn, float const recoveryDuration)
{
	TObjectPtr<UAnimSequence> const sequence = clip.LoadSynchronous();
	TObjectPtr<UAnimSequence> const target = idle.LoadSynchronous();
	if (!IsValid(sequence) || !IsValid(target) || sequence->GetSkeleton() != target->GetSkeleton())
	{
		return false;
	}
	auto const& skeleton = sequence->GetSkeleton()->GetReferenceSkeleton();
	auto const spine = skeleton.FindBoneIndex(TEXT("Spine02"));
	if (spine == INDEX_NONE)
	{
		return false;
	}
	TArray<FName> names;
	sequence->GetDataModel()->GetBoneTrackNames(names);
	auto const frames = sequence->GetDataModel()->GetNumberOfFrames();
	auto& controller = sequence->GetController();
	controller.OpenBracket(FText::FromString(TEXT("대기 자세와 동작 시작·종료 연결")), false);
	for (auto const name : names)
	{
		auto const bone = skeleton.FindBoneIndex(name);
		auto ancestor = bone;
		while (ancestor != INDEX_NONE && ancestor != spine)
		{
			ancestor = skeleton.GetParentIndex(ancestor);
		}
		if (ancestor != spine)
		{
			continue;
		}
		FTransform standing;
		target->GetBoneTransform(standing, FSkeletonPoseBoneIndex(bone), FAnimExtractContext(0.0), true);
		TArray<FVector3f> positions;
		TArray<FQuat4f> rotations;
		TArray<FVector3f> scales;
		for (int32 frame = 0; frame <= frames; ++frame)
		{
			auto const time = sequence->GetPlayLength() * static_cast<double>(frame) / frames;
			auto const remaining = sequence->GetPlayLength() - time;
			auto const edge = blendIn ? FMath::Min(time, remaining) : remaining;
			auto const alpha = FMath::SmoothStep(0.0, static_cast<double>(FMath::Max(recoveryDuration, 0.01F)), edge);
			FTransform original;
			sequence->GetBoneTransform(original, FSkeletonPoseBoneIndex(bone), FAnimExtractContext(time), true);
			FTransform result;
			result.Blend(standing, original, alpha);
			positions.Add(FVector3f(result.GetTranslation()));
			rotations.Add(FQuat4f(result.GetRotation()));
			scales.Add(FVector3f(result.GetScale3D()));
		}
		controller.SetBoneTrackKeys(name, positions, rotations, scales, false);
	}
	controller.NotifyPopulated();
	controller.CloseBracket(false);
	sequence->MarkPackageDirty();
	return true;
}

bool ULocomotionAnimationEditorLibrary::UseStrideSpeed(TSoftObjectPtr<UAnimBlueprint> blueprint)
{
	TObjectPtr<UAnimBlueprint> const target = blueprint.LoadSynchronous();
	if (!IsValid(target))
	{
		return false;
	}
	TArray<TObjectPtr<UEdGraph>> graphs = target->FunctionGraphs;
	for (int32 index = 0; index < graphs.Num(); ++index)
	{
		auto const graph = graphs[index];
		for (auto const& child : graph->SubGraphs)
		{
			graphs.AddUnique(child);
		}
		for (auto const& item : graph->Nodes)
		{
			TObjectPtr<UK2Node_VariableGet> const getter = Cast<UK2Node_VariableGet>(item);
			if (IsValid(getter) && getter->VariableReference.GetMemberName() == TEXT("_speed"))
			{
				TArray<TPair<TObjectPtr<UEdGraphNode>, FName>> links;
				for (auto const& pin : getter->FindPinChecked(TEXT("_speed"))->LinkedTo)
				{
					links.Emplace(pin->GetOwningNode(), pin->PinName);
				}
				getter->FindPinChecked(TEXT("_speed"))->BreakAllPinLinks();
				getter->VariableReference.SetSelfMember(TEXT("_strideSpeed"));
				getter->ReconstructNode();
				for (auto const& link : links)
				{
					getter->FindPinChecked(TEXT("_strideSpeed"))->MakeLinkTo(link.Key->FindPinChecked(link.Value));
				}
			}
		}
	}
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(target);
	FKismetEditorUtilities::CompileBlueprint(target);
	target->MarkPackageDirty();
	return target->Status != BS_Error;
}

bool ULocomotionAnimationEditorLibrary::BakePlantedStance(TSoftObjectPtr<UAnimSequence> clip, bool const landing)
{
	TObjectPtr<UAnimSequence> const sequence = clip.LoadSynchronous();
	if (!IsValid(sequence) || !IsValid(sequence->GetSkeleton()))
	{
		return false;
	}
	auto const& skeleton = sequence->GetSkeleton()->GetReferenceSkeleton();
	auto const& reference = skeleton.GetRefBonePose();
	auto const hips = skeleton.FindBoneIndex(TEXT("Hips"));
	if (hips != 0)
	{
		return false;
	}
	TArray<int32> modified = {hips};
	for (auto const name : {TEXT("LeftUpLeg"), TEXT("LeftLeg"), TEXT("LeftFoot"), TEXT("LeftToeBase"),
		TEXT("RightUpLeg"), TEXT("RightLeg"), TEXT("RightFoot"), TEXT("RightToeBase")})
	{
		auto const bone = skeleton.FindBoneIndex(name);
		if (bone == INDEX_NONE)
		{
			return false;
		}
		modified.Add(bone);
	}
	auto root = reference[hips];
	auto rootLocation = root.GetLocation();
	rootLocation.X = 0;
	rootLocation.Y = 0;
	root.SetLocation(rootLocation);
	TArray<FTransform> neutral;
	for (int32 bone = 0; bone < reference.Num(); ++bone)
	{
		auto const parent = skeleton.GetParentIndex(bone);
		neutral.Add(parent == INDEX_NONE ? root : reference[bone] * neutral[parent]);
	}
	auto const frames = sequence->GetDataModel()->GetNumberOfFrames();
	if (frames < 1)
	{
		return false;
	}
	FTransform endRoot;
	sequence->GetBoneTransform(endRoot, FSkeletonPoseBoneIndex(hips), FAnimExtractContext(sequence->GetPlayLength()), true);
	TArray<TArray<FTransform>> keys;
	keys.SetNum(modified.Num());
	for (int32 frame = 0; frame <= frames; ++frame)
	{
		auto world = neutral;
		if (landing)
		{
			FTransform originalRoot;
			sequence->GetBoneTransform(originalRoot, FSkeletonPoseBoneIndex(hips),
				FAnimExtractContext(sequence->GetPlayLength() * static_cast<double>(frame) / frames), true);
			// 착지의 낮아지는 골반은 남기고 발은 같은 위치에 둔다.
			auto const drop = FMath::Clamp(originalRoot.GetLocation().Z - endRoot.GetLocation().Z, -12.0, 0.0);
			for (auto& transform : world)
			{
				transform.AddToTranslation(FVector(0, 0, drop));
			}
			for (int32 side = 0; side < 2; ++side)
			{
				auto const offset = 1 + side * 4;
				auto const thigh = modified[offset];
				auto const knee = modified[offset + 1];
				auto const foot = modified[offset + 2];
				AnimationCore::SolveTwoBoneIK(world[thigh], world[knee], world[foot],
					neutral[knee].GetLocation() + FVector(0, 100, 0), neutral[foot].GetLocation(), false, 1.0, 1.0);
				world[foot].SetRotation(neutral[foot].GetRotation());
				world[modified[offset + 3]] = reference[modified[offset + 3]] * world[foot];
			}
		}
		for (int32 index = 0; index < modified.Num(); ++index)
		{
			auto const bone = modified[index];
			auto const parent = skeleton.GetParentIndex(bone);
			keys[index].Add(parent == INDEX_NONE ? world[bone] : world[bone].GetRelativeTransform(world[parent]));
		}
	}
	auto& controller = sequence->GetController();
	controller.OpenBracket(FText::FromString(TEXT("대기와 착지 발 기준 통일")), false);
	for (int32 index = 0; index < modified.Num(); ++index)
	{
		TArray<FVector3f> positions;
		TArray<FQuat4f> rotations;
		TArray<FVector3f> scales;
		for (auto const& transform : keys[index])
		{
			positions.Add(FVector3f(transform.GetTranslation()));
			rotations.Add(FQuat4f(transform.GetRotation()));
			scales.Add(FVector3f(transform.GetScale3D()));
		}
		auto const name = skeleton.GetBoneName(modified[index]);
		controller.AddBoneCurve(name, false);
		controller.SetBoneTrackKeys(name, positions, rotations, scales, false);
	}
	controller.NotifyPopulated();
	controller.CloseBracket(false);
	sequence->MarkPackageDirty();
	return true;
}
