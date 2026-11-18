#include "AmbientNpcEditorLibrary.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "Animation/Skeleton.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_SequencePlayer.h"
#include "AnimGraphNode_Slot.h"
#include "AssetToolsModule.h"
#include "Factories/AnimBlueprintFactory.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "Engine/SkeletalMesh.h"
#include "AssetRegistry/AssetRegistryModule.h"

bool UAmbientNpcEditorLibrary::RetargetResidentClip(TSoftObjectPtr<UAnimSequence> const source, TSoftObjectPtr<USkeletalMesh> const mesh, FString const& path, bool const seated)
{
	TObjectPtr<UAnimSequence> const original = source.LoadSynchronous();
	TObjectPtr<USkeletalMesh> const target = mesh.LoadSynchronous();
	if (!IsValid(original) || !IsValid(target))
	{
		return false;
	}
	// 메시 재가져오기 후 골격에 남은 이전 관절 위치가 새 포즈를 덮지 않게 맞춘다.
	target->GetSkeleton()->UpdateReferencePoseFromMesh(target);
	target->GetSkeleton()->SetBoneTranslationRetargetingMode(0, EBoneTranslationRetargetingMode::Animation, true);
	target->GetSkeleton()->MarkPackageDirty();
	auto const& from = original->GetSkeleton()->GetReferenceSkeleton();
	auto const& to = target->GetSkeleton()->GetReferenceSkeleton();
	TArray<FTransform> fromReference;
	TArray<FTransform> toReference;
	TArray<int32> matches;
	TArray<int32> children;
	for (int32 bone = 0; bone < from.GetNum(); ++bone)
	{
		auto const parent = from.GetParentIndex(bone);
		fromReference.Add(parent == INDEX_NONE ? from.GetRefBonePose()[bone] : from.GetRefBonePose()[bone] * fromReference[parent]);
	}
	for (int32 bone = 0; bone < to.GetNum(); ++bone)
	{
		auto const parent = to.GetParentIndex(bone);
		toReference.Add(parent == INDEX_NONE ? to.GetRefBonePose()[bone] : to.GetRefBonePose()[bone] * toReference[parent]);
		matches.Add(from.FindBoneIndex(to.GetBoneName(bone)));
		int32 child = INDEX_NONE;
		for (int32 candidate = bone + 1; candidate < to.GetNum(); ++candidate)
		{
			if (to.GetParentIndex(candidate) == bone)
			{
				child = candidate;
				break;
			}
		}
		if (to.GetBoneName(bone) == TEXT("Hips"))
		{
			child = to.FindBoneIndex(TEXT("Spine"));
		}
		children.Add(child);
	}
	auto const sourceHip = from.FindBoneIndex(TEXT("Hips"));
	auto const targetHip = to.FindBoneIndex(TEXT("Hips"));
	if (sourceHip == INDEX_NONE || targetHip == INDEX_NONE)
	{
		return false;
	}
	auto const proportion = toReference[targetHip].GetLocation().Z / fromReference[sourceHip].GetLocation().Z;
	auto const handOnSeatRotation = [&](int32 const hand)
	{
		// 손끝 보조 뼈 대신 원본 손 메시에서 측정한 손가락·손등 방향을 사용한다.
		auto const sign = to.GetBoneName(hand).ToString().StartsWith(TEXT("Left")) ? 1.0 : -1.0;
		auto const dorsal = FVector(sign * 0.922, -0.189, 0.34).GetSafeNormal();
		auto const fingers = FVector::VectorPlaneProject(FVector(sign * 0.005, -0.0313, -0.070), dorsal).GetSafeNormal();
		auto const aim = FQuat::FindBetweenNormals(fingers, FVector(0, 1, 0));
		auto const palm = FVector::VectorPlaneProject(aim.RotateVector(dorsal), FVector(0, 1, 0)).GetSafeNormal();
		return (FQuat::FindBetweenNormals(palm, FVector(0, 0, 1)) * aim * toReference[hand].GetRotation()).GetNormalized();
	};
	auto const frames = FMath::Max(1, FMath::RoundToInt(original->GetPlayLength() * 60));
	TArray<TArray<FTransform>> sourcePoses;
	auto const shinAngle = [&](TArray<FTransform> const& pose, bool const left)
	{
		auto const knee = from.FindBoneIndex(left ? TEXT("LeftLeg") : TEXT("RightLeg"));
		auto const ankle = from.FindBoneIndex(left ? TEXT("LeftFoot") : TEXT("RightFoot"));
		auto const direction = pose[ankle].GetLocation() - pose[knee].GetLocation();
		return FMath::Atan2(direction.Y, -direction.Z);
	};
	FVector2D leftBounds(TNumericLimits<double>::Max(), TNumericLimits<double>::Lowest());
	FVector2D rightBounds = leftBounds;
	for (int32 frame = 0; frame <= frames; ++frame)
	{
		auto const time = original->GetPlayLength() * static_cast<double>(frame) / frames;
		TArray<FTransform> sourceWorld;
		for (int32 bone = 0; bone < from.GetNum(); ++bone)
		{
			FTransform local;
			original->GetBoneTransform(local, FSkeletonPoseBoneIndex(bone), FAnimExtractContext(time), true);
			auto const parent = from.GetParentIndex(bone);
			sourceWorld.Add(parent == INDEX_NONE ? local : local * sourceWorld[parent]);
		}
		if (seated)
		{
			auto const leftAngle = shinAngle(sourceWorld, true);
			auto const rightAngle = shinAngle(sourceWorld, false);
			leftBounds.X = FMath::Min(leftBounds.X, leftAngle);
			leftBounds.Y = FMath::Max(leftBounds.Y, leftAngle);
			rightBounds.X = FMath::Min(rightBounds.X, rightAngle);
			rightBounds.Y = FMath::Max(rightBounds.Y, rightAngle);
		}
		sourcePoses.Add(MoveTemp(sourceWorld));
	}
	auto const seatedSwing = [&](TArray<FTransform> const& pose, bool const left)
	{
		auto const bounds = left ? leftBounds : rightBounds;
		auto const center = (bounds.X + bounds.Y) * 0.5;
		auto const amplitude = FMath::Max((bounds.Y - bounds.X) * 0.5, 0.001);
		// 원본의 좌우 타이밍과 차는 흐름을 유지하고 무릎 아래의 진폭만 줄인다.
		auto const scale = FMath::Min(0.9, FMath::DegreesToRadians(22.0) / amplitude);
		return FMath::DegreesToRadians(8.0) + (shinAngle(pose, left) - center) * scale;
	};
	TArray<TArray<FTransform>> poses;
	for (int32 frame = 0; frame <= frames; ++frame)
	{
		auto const time = original->GetPlayLength() * static_cast<double>(frame) / frames;
		auto const& sourceWorld = sourcePoses[frame];
		TArray<FTransform> targetWorld;
		TArray<FTransform> localPose;
		for (int32 bone = 0; bone < to.GetNum(); ++bone)
		{
			auto const parent = to.GetParentIndex(bone);
			auto local = to.GetRefBonePose()[bone];
			auto const match = matches[bone];
			if (match != INDEX_NONE)
			{
				auto rotation = sourceWorld[match].GetRotation() * fromReference[match].GetRotation().Inverse() * toReference[bone].GetRotation();
				auto const child = children[bone];
				if (child != INDEX_NONE && matches[child] != INDEX_NONE)
				{
					auto direction = (sourceWorld[matches[child]].GetLocation() - sourceWorld[match].GetLocation()).GetSafeNormal();
					auto const name = to.GetBoneName(bone).ToString();
					if (!seated && (name.EndsWith(TEXT("Arm"))))
					{
						// 원본 팔 방향에서 필요한 만큼만 회전해 소매가 축 주위로 비틀리지 않게 한다.
						rotation = toReference[bone].GetRotation();
					}
					if (!seated && path.Contains(TEXT("Idle")) && (name == TEXT("LeftArm") || name == TEXT("RightArm")))
					{
						// 몸통에 소매를 압착하지 않도록 팔을 아주 조금 벌린 편안한 대기 자세를 사용한다.
						direction = FVector(name.StartsWith(TEXT("Left")) ? 0.18 : -0.18, 0.02, -1).GetSafeNormal();
					}
					if (seated)
					{
						if (name.EndsWith(TEXT("Arm")))
						{
							auto const hand = to.FindBoneIndex(FName(name.StartsWith(TEXT("Left")) ? TEXT("LeftHand") : TEXT("RightHand")));
							// 손과 팔뚝을 같은 회전 기준에서 맞춰 손목 비틀림으로 팔이 가늘어지지 않게 한다.
							auto const palmRotation = handOnSeatRotation(hand) * toReference[hand].GetRotation().Inverse() * toReference[bone].GetRotation();
							// 손의 회전을 위팔까지 전부 강제하지 않고 두 팔 구간에 같은 기준을 적용한다.
							rotation = FQuat::Slerp(toReference[bone].GetRotation(), palmRotation, 0.5).GetNormalized();
						}
						// 몸통을 세우고 허벅지를 낮춰 원래 길이의 치마가 다리 위에 놓이게 한다.
						if (name.StartsWith(TEXT("Spine")) || name == TEXT("Neck") || name == TEXT("Head"))
						{
							direction = FVector(0, 0.015 * FMath::Sin(time * 3), 1).GetSafeNormal();
						}
						else if (name.EndsWith(TEXT("UpLeg")))
						{
							direction = FVector(0, 0.574, -0.819).GetSafeNormal();
						}
						else if (name == TEXT("LeftLeg") || name == TEXT("RightLeg"))
						{
							auto const swing = seatedSwing(sourceWorld, name.StartsWith(TEXT("Left")));
							direction = FVector(0, FMath::Sin(swing), -FMath::Cos(swing));
							rotation = toReference[bone].GetRotation();
						}
						else if (name.EndsWith(TEXT("ForeArm")))
						{
							auto const joint = targetWorld[parent].TransformPosition(local.GetTranslation());
							auto const hip = targetWorld[targetHip].GetLocation();
							auto const goal = hip + FVector(name.StartsWith(TEXT("Left")) ? 28 : -28, -8, -6);
							direction = (goal - joint).GetSafeNormal();
						}
						else if (name == TEXT("LeftArm") || name == TEXT("RightArm"))
						{
							// 두 관절의 길이를 유지한 채 의자 위의 손 위치를 향해 팔꿈치를 바깥으로 굽힌다.
							auto const sign = name.StartsWith(TEXT("Left")) ? 1.0 : -1.0;
							auto const joint = targetWorld[parent].TransformPosition(local.GetTranslation());
							auto const goal = targetWorld[targetHip].GetLocation() + FVector(sign * 28, -8, -6);
							auto const hand = to.FindBoneIndex(FName(*(name.StartsWith(TEXT("Left")) ? FString(TEXT("LeftHand")) : FString(TEXT("RightHand")))));
							auto const upperLength = to.GetRefBonePose()[child].GetTranslation().Size();
							auto const lowerLength = to.GetRefBonePose()[hand].GetTranslation().Size();
							auto const axisToGoal = (goal - joint).GetSafeNormal();
							auto const distance = FMath::Clamp((goal - joint).Size(), FMath::Abs(upperLength - lowerLength) + 0.1, upperLength + lowerLength - 0.1);
							auto const along = (upperLength * upperLength - lowerLength * lowerLength + distance * distance) / (2 * distance);
							auto const across = FMath::Sqrt(FMath::Max(0.0, upperLength * upperLength - along * along));
							auto const pole = FVector::VectorPlaneProject(FVector(sign * 0.15, -1, 0), axisToGoal).GetSafeNormal();
							direction = (axisToGoal * along + pole * across).GetSafeNormal();
						}
						else if (name.EndsWith(TEXT("Foot")))
						{
							auto const swing = seatedSwing(sourceWorld, name.StartsWith(TEXT("Left")));
							// 발목만 따로 까딱이지 않도록 발도 종아리의 무릎 회전을 따라간다.
							direction = FQuat(FVector(1, 0, 0), swing).RotateVector(FVector(0, 1, -0.12).GetSafeNormal());
							rotation = toReference[bone].GetRotation();
						}
					}
					auto const axis = to.GetRefBonePose()[child].GetTranslation().GetSafeNormal();
					rotation = (FQuat::FindBetweenNormals(rotation.RotateVector(axis), direction) * rotation).GetNormalized();
				}
				auto const name = to.GetBoneName(bone);
				if ((name == TEXT("LeftHand") || name == TEXT("RightHand")) && parent != INDEX_NONE)
				{
					// 손가락 골격이 없는 주민 모델은 원본 손목 회전을 그대로 옮기면 손이 접힌다.
					// 기준 자세의 손목 각도를 유지해 팔뚝과 손이 자연스럽게 이어지게 한다.
					rotation = targetWorld[parent].GetRotation() * to.GetRefBonePose()[bone].GetRotation();
					if (seated)
					{
						rotation = handOnSeatRotation(bone);
					}
				}
				if (seated && (name == TEXT("Hips") || name.ToString().EndsWith(TEXT("Shoulder"))))
				{
					rotation = toReference[bone].GetRotation();
				}
				if ((seated || path.Contains(TEXT("Idle"))) && (name == TEXT("Neck") || name == TEXT("Head")))
				{
					// 기본 대기에서는 원본의 숙인 고개를 가져오지 않고 모델의 정면 시선을 유지한다.
					rotation = toReference[bone].GetRotation();
				}
				if (path.Contains(TEXT("Acknowledging")))
				{
					if (name == TEXT("Hips") || name.ToString().StartsWith(TEXT("Spine")))
					{
						rotation = toReference[bone].GetRotation();
					}
					else if (name == TEXT("Neck") || name == TEXT("Head"))
					{
						auto const head = from.FindBoneIndex(TEXT("Head"));
						auto const delta = (sourceWorld[head].GetRotation() * sourcePoses[0][head].GetRotation().Inverse()).GetNormalized();
						auto const forward = delta.RotateVector(FVector(0, 1, 0));
						auto const nod = FMath::Clamp(FMath::Atan2(forward.Z, forward.Y) * 0.4, FMath::DegreesToRadians(-12.0), FMath::DegreesToRadians(2.0));
						// 원본 첫 자세를 정면으로 잡고 작은 끄덕임만 목과 머리에 나누어 적용한다.
						rotation = FQuat(FVector(1, 0, 0), nod * (name == TEXT("Neck") ? 0.35 : 1.0)) * toReference[bone].GetRotation();
					}
				}
				local.SetRotation(parent == INDEX_NONE ? rotation : (targetWorld[parent].GetRotation().Inverse() * rotation).GetNormalized());
				if (bone == targetHip)
				{
					auto delta = (sourceWorld[match].GetTranslation() - fromReference[match].GetTranslation()) * proportion;
					if (seated)
					{
						delta.X = 0;
						delta.Y = 0;
					}
					local.SetTranslation(local.GetTranslation() + delta);
				}
			}
			localPose.Add(local);
			targetWorld.Add(parent == INDEX_NONE ? local : local * targetWorld[parent]);
		}
		if (!seated && path.Contains(TEXT("Waving")))
		{
			auto const arm = to.FindBoneIndex(TEXT("RightArm"));
			auto const forearm = to.FindBoneIndex(TEXT("RightForeArm"));
			auto const hand = to.FindBoneIndex(TEXT("RightHand"));
			auto const head = to.FindBoneIndex(TEXT("Head"));
			auto const sourceHand = from.FindBoneIndex(TEXT("RightHand"));
			auto const sourceHead = from.FindBoneIndex(TEXT("Head"));
			auto const joint = targetWorld[arm].GetLocation();
			auto offset = (sourceWorld[sourceHand].GetLocation() - sourceWorld[sourceHead].GetLocation()) * proportion;
			offset.X *= 1.1;
			offset.Y *= 0.75;
			auto const goal = targetWorld[head].GetLocation() + offset;
			auto const upperLength = to.GetRefBonePose()[forearm].GetTranslation().Size();
			auto const lowerLength = to.GetRefBonePose()[hand].GetTranslation().Size();
			auto const middle = from.FindBoneIndex(TEXT("RightHandMiddle1"));
			auto const tip = from.FindBoneIndex(TEXT("RightHandMiddle3"));
			auto const fingerDirection = middle != INDEX_NONE && tip != INDEX_NONE ? FVector::VectorPlaneProject(sourceWorld[tip].GetLocation() - sourceWorld[middle].GetLocation(), FVector(0, 1, 0)).GetSafeNormal() : FVector(0, 0, 1);
			auto const forearmDirection = FVector(fingerDirection.X * 0.25, 0.15, FMath::Max(0.8, fingerDirection.Z)).GetSafeNormal();
			auto const elbowHeight = FMath::Clamp(goal.Z - lowerLength * forearmDirection.Z - joint.Z, -upperLength * 0.9, upperLength * 0.9);
			auto const radius = FMath::Sqrt(FMath::Max(0.0, upperLength * upperLength - elbowHeight * elbowHeight));
			auto const outward = FVector::VectorPlaneProject(goal - joint - forearmDirection * lowerLength, FVector(0, 0, 1)).GetSafeNormal();
			// 팔뚝이 거의 위를 향하게 유지하고 체형 차이는 팔꿈치의 옆 위치로 흡수한다.
			auto const elbow = joint + outward * radius + FVector(0, 0, elbowHeight);
			auto const wrist = elbow + forearmDirection * lowerLength;
			// 손가락 뼈 대신 각 주민 손 메시에서 측정한 손등과 손가락 방향을 사용한다.
			auto const dorsal = path.Contains(TEXT("Market")) ? FVector(0.095743, 0.098957, 0.990475) : path.Contains(TEXT("Guard")) ? FVector(-0.514171, -0.104572, 0.851289) : path.Contains(TEXT("Innkeeper")) ? FVector(-0.248004, -0.013126, 0.968670) : FVector(-0.005484, 0.156461, 0.987669);
			auto const fingers = path.Contains(TEXT("Market")) ? FVector(-0.908068, 0.416268, 0.046188) : path.Contains(TEXT("Guard")) ? FVector(-0.821223, -0.226305, -0.523811) : path.Contains(TEXT("Innkeeper")) ? FVector(-0.905127, -0.353274, -0.236522) : FVector(-0.999772, 0.019542, -0.008647);
			auto const align = [&](FVector const& referenceAxis, FVector const& direction, FQuat const& referenceRotation, double const twistWeight)
			{
				auto const swing = FQuat::FindBetweenNormals(referenceAxis.GetSafeNormal(), direction.GetSafeNormal());
				auto const current = FVector::VectorPlaneProject(swing.RotateVector(dorsal), direction.GetSafeNormal()).GetSafeNormal();
				auto const desired = FVector::VectorPlaneProject(FVector(0, -1, 0), direction.GetSafeNormal()).GetSafeNormal();
				auto const twist = FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(current, desired), twistWeight);
				return (twist * swing * referenceRotation).GetNormalized();
			};
			auto const armRotation = align(toReference[forearm].GetLocation() - toReference[arm].GetLocation(), elbow - joint, toReference[arm].GetRotation(), 1.0);
			auto const forearmRotation = align(toReference[hand].GetLocation() - toReference[forearm].GetLocation(), wrist - elbow, toReference[forearm].GetRotation(), 1.0);
			auto const desiredHandRotation = align(fingers, fingerDirection, toReference[hand].GetRotation(), 1.0);
			auto const neutralHandRotation = forearmRotation * to.GetRefBonePose()[hand].GetRotation();
			auto const wristAngle = neutralHandRotation.AngularDistance(desiredHandRotation);
			auto const wristBlend = FMath::Min(1.0, FMath::DegreesToRadians(35.0) / FMath::Max(wristAngle, 0.001));
			auto const handRotation = FQuat::Slerp(neutralHandRotation, desiredHandRotation, wristBlend).GetNormalized();
			// 관절 길이와 메시를 유지하면서 손 높이와 팔꿈치의 굽힘 위치를 함께 맞춘다.
			localPose[arm].SetRotation((targetWorld[to.GetParentIndex(arm)].GetRotation().Inverse() * armRotation).GetNormalized());
			localPose[forearm].SetRotation((armRotation.Inverse() * forearmRotation).GetNormalized());
			localPose[hand].SetRotation((forearmRotation.Inverse() * handRotation).GetNormalized());
			targetWorld.Reset();
			for (int32 bone = 0; bone < to.GetNum(); ++bone)
			{
				auto const parent = to.GetParentIndex(bone);
				targetWorld.Add(parent == INDEX_NONE ? localPose[bone] : localPose[bone] * targetWorld[parent]);
			}
		}
		if (!seated)
		{
			auto const left = to.FindBoneIndex(TEXT("LeftFoot"));
			auto const right = to.FindBoneIndex(TEXT("RightFoot"));
			auto const offset = FMath::Min(toReference[left].GetLocation().Z, toReference[right].GetLocation().Z) - FMath::Min(targetWorld[left].GetLocation().Z, targetWorld[right].GetLocation().Z);
			localPose[targetHip].AddToTranslation(FVector(0, 0, offset));
		}
		poses.Add(MoveTemp(localPose));
	}
	TObjectPtr<UAnimSequence> result = LoadObject<UAnimSequence>(nullptr, *path);
	auto const created = !IsValid(result);
	if (created)
	{
		result = NewObject<UAnimSequence>(CreatePackage(*path), *FPackageName::GetLongPackageAssetName(path), RF_Public | RF_Standalone);
	}
	result->SetSkeleton(target->GetSkeleton());
	result->SetPreviewMesh(target);
	result->SetRetargetSourceAsset(target);
	result->RetargetSourceAssetReferencePose = to.GetRefBonePose();
	auto& controller = result->GetController();
	controller.InitializeModel();
	controller.OpenBracket(FText::FromString(TEXT("원본 관절 방향을 유지한 주민 모션")), false);
	controller.RemoveAllBoneTracks(false);
	controller.SetFrameRate(FFrameRate(60, 1), false);
	controller.SetNumberOfFrames(FFrameNumber(frames), false);
	for (int32 bone = 0; bone < to.GetNum(); ++bone)
	{
		TArray<FVector3f> positions;
		TArray<FQuat4f> rotations;
		TArray<FVector3f> scales;
		for (auto const& pose : poses)
		{
			positions.Add(FVector3f(pose[bone].GetTranslation()));
			rotations.Add(FQuat4f(pose[bone].GetRotation()));
			scales.Add(FVector3f(pose[bone].GetScale3D()));
		}
		auto const name = to.GetBoneName(bone);
		controller.AddBoneCurve(name, false);
		controller.SetBoneTrackKeys(name, positions, rotations, scales, false);
	}
	controller.NotifyPopulated();
	controller.CloseBracket(false);
	result->bEnableRootMotion = false;
	if (created)
	{
		FAssetRegistryModule::AssetCreated(result);
	}
	result->MarkPackageDirty();
	return true;
}

bool UAmbientNpcEditorLibrary::ReduceSeatedLegLift(TSoftObjectPtr<UAnimSequence> const clip)
{
	TObjectPtr<UAnimSequence> const sequence = clip.LoadSynchronous();
	if (!IsValid(sequence) || !IsValid(sequence->GetSkeleton()))
	{
		return false;
	}
	auto const& skeleton = sequence->GetSkeleton()->GetReferenceSkeleton();
	auto const frames = sequence->GetDataModel()->GetNumberOfFrames();
	auto& controller = sequence->GetController();
	controller.OpenBracket(FText::FromString(TEXT("앉은 자세의 발 차올림 완화")), false);
	for (auto const& side : {FString(TEXT("Left")), FString(TEXT("Right"))})
	{
		auto const foot = skeleton.FindBoneIndex(FName(*(side + TEXT("Foot"))));
		auto const hip = skeleton.FindBoneIndex(TEXT("Hips"));
		if (foot == INDEX_NONE || hip == INDEX_NONE)
		{
			controller.CloseBracket(false);
			return false;
		}
		int32 anchorFrame = 0;
		double minimum = TNumericLimits<double>::Max();
		for (int32 frame = 0; frame <= frames; ++frame)
		{
			auto const time = sequence->GetPlayLength() * static_cast<double>(frame) / frames;
			TArray<FTransform> world;
			for (int32 bone = 0; bone < skeleton.GetNum(); ++bone)
			{
				FTransform local;
				sequence->GetBoneTransform(local, FSkeletonPoseBoneIndex(bone), FAnimExtractContext(time), true);
				auto const parent = skeleton.GetParentIndex(bone);
				world.Add(parent == INDEX_NONE ? local : local * world[parent]);
			}
			auto const height = world[foot].GetLocation().Z - world[hip].GetLocation().Z;
			if (height < minimum)
			{
				minimum = height;
				anchorFrame = frame;
			}
		}
		for (auto const& part : {FString(TEXT("UpLeg")), FString(TEXT("Leg"))})
		{
			auto const name = FName(*(side + part));
			auto const bone = skeleton.FindBoneIndex(name);
			FTransform anchor;
			sequence->GetBoneTransform(anchor, FSkeletonPoseBoneIndex(bone), FAnimExtractContext(sequence->GetPlayLength() * anchorFrame / frames), true);
			TArray<FVector3f> positions;
			TArray<FQuat4f> rotations;
			TArray<FVector3f> scales;
			for (int32 frame = 0; frame <= frames; ++frame)
			{
				FTransform local;
				sequence->GetBoneTransform(local, FSkeletonPoseBoneIndex(bone), FAnimExtractContext(sequence->GetPlayLength() * frame / frames), true);
				positions.Add(FVector3f(local.GetTranslation()));
				rotations.Add(FQuat4f(FQuat::Slerp(anchor.GetRotation(), local.GetRotation(), part == TEXT("UpLeg") ? 0.15 : 0.25).GetNormalized()));
				scales.Add(FVector3f(local.GetScale3D()));
			}
			controller.SetBoneTrackKeys(name, positions, rotations, scales, false);
		}
	}
	controller.NotifyPopulated();
	controller.CloseBracket(false);
	sequence->MarkPackageDirty();
	return true;
}

TSoftObjectPtr<UAnimBlueprint> UAmbientNpcEditorLibrary::BuildIdleBlueprint(TSoftObjectPtr<UAnimSequence> const idle, FString const& path)
{
	TObjectPtr<UAnimSequence> const clip = idle.LoadSynchronous();
	if (!IsValid(clip))
	{
		return {};
	}
	TObjectPtr<UAnimBlueprint> blueprint = LoadObject<UAnimBlueprint>(nullptr, *path);
	if (!IsValid(blueprint))
	{
		TObjectPtr<UAnimBlueprintFactory> const factory = NewObject<UAnimBlueprintFactory>();
		factory->TargetSkeleton = clip->GetSkeleton();
		factory->ParentClass = UAnimInstance::StaticClass();
		auto& assets = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get();
		blueprint = Cast<UAnimBlueprint>(assets.CreateAsset(FPackageName::GetLongPackageAssetName(path), FPackageName::GetLongPackagePath(path), UAnimBlueprint::StaticClass(), factory));
	}
	if (!IsValid(blueprint))
	{
		return {};
	}
	for (auto const& graph : blueprint->FunctionGraphs)
	{
		if (graph->GetFName() != TEXT("AnimGraph"))
		{
			continue;
		}
		TObjectPtr<UAnimGraphNode_Root> root;
		for (auto const& node : graph->Nodes)
		{
			if (TObjectPtr<UAnimGraphNode_Root> const output = Cast<UAnimGraphNode_Root>(node))
			{
				root = output;
			}
		}
		if (!IsValid(root))
		{
			return {};
		}
		// 생성 도구를 다시 실행해도 기존 그래프에 노드가 중복되지 않는다.
		auto const nodes = graph->Nodes;
		for (auto const& node : nodes)
		{
			if (node != root)
			{
				FBlueprintEditorUtils::RemoveNode(blueprint, node, true);
			}
		}
		TObjectPtr<UAnimGraphNode_SequencePlayer> const player = NewObject<UAnimGraphNode_SequencePlayer>(graph);
		graph->AddNode(player); player->CreateNewGuid(); player->PostPlacedNewNode(); player->AllocateDefaultPins();
		player->Node.SetSequence(clip); player->Node.SetLoopAnimation(true); player->ReconstructNode(); player->NodePosX = -500;
		TObjectPtr<UAnimGraphNode_Slot> const slot = NewObject<UAnimGraphNode_Slot>(graph);
		graph->AddNode(slot); slot->CreateNewGuid(); slot->PostPlacedNewNode(); slot->AllocateDefaultPins(); slot->Node.SlotName = TEXT("DefaultSlot"); slot->NodePosX = -250;
		player->FindPinChecked(TEXT("Pose"))->MakeLinkTo(slot->FindPinChecked(TEXT("Source")));
		slot->FindPinChecked(TEXT("Pose"))->MakeLinkTo(root->FindPinChecked(TEXT("Result")));
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(blueprint);
		FKismetEditorUtilities::CompileBlueprint(blueprint);
		blueprint->MarkPackageDirty();
		return blueprint->Status != BS_Error ? blueprint : TSoftObjectPtr<UAnimBlueprint>();
	}
	return {};
}
