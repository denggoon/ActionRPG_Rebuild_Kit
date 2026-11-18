#include "AnimationPostureBaker.h"

#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimData/IAnimationDataModel.h"

namespace
{
	FQuat LimitCorrection(FQuat const& original, FQuat const& corrected, float const degrees)
	{
		auto const angle = original.AngularDistance(corrected);
		auto const alpha = angle > UE_SMALL_NUMBER ? FMath::Min(1.0F, FMath::DegreesToRadians(degrees) / angle) : 1.0F;
		return FQuat::Slerp(original, corrected, alpha).GetNormalized();
	}
}

bool UAnimationPostureBaker::BakePosture(TSoftObjectPtr<UAnimSequence> clip,
	FAnimationPostureSettings const& settings)
{
	TObjectPtr<UAnimSequence> const original = clip.LoadSynchronous();
	if (!IsValid(original) || !IsValid(original->GetSkeleton()) ||
		!FMath::IsFinite(settings._neckForwardRatio) || !FMath::IsFinite(settings._gazeMotionScale) ||
		!FMath::IsFinite(settings._headRollMotionScale) || settings._headRollMotionScale < 0.0F || settings._headRollMotionScale > 1.0F ||
		!FMath::IsFinite(settings._gazeOffsetDegrees) || !FMath::IsFinite(settings._minimumGazeDegrees) ||
		!FMath::IsFinite(settings._maximumGazeDegrees) ||
		!FMath::IsFinite(settings._neckCorrectionLimitDegrees) || settings._neckCorrectionLimitDegrees < 0.0F || settings._neckCorrectionLimitDegrees > 180.0F ||
		!FMath::IsFinite(settings._headCorrectionLimitDegrees) || settings._headCorrectionLimitDegrees < 0.0F || settings._headCorrectionLimitDegrees > 180.0F ||
		settings._minimumGazeDegrees > settings._maximumGazeDegrees ||
		settings._minimumGazeDegrees < -89.0F || settings._maximumGazeDegrees > 89.0F)
	{
		return false;
	}
	auto const frames = original->GetDataModel()->GetNumberOfFrames();
	if (frames < 1)
	{
		return false;
	}
	auto const& skeleton = original->GetSkeleton()->GetReferenceSkeleton();
	TArray<FName> trackNames;
	original->GetDataModel()->GetBoneTrackNames(trackNames);
	auto const neckIndex = skeleton.FindBoneIndex(settings._neckBone);
	auto const headIndex = skeleton.FindBoneIndex(settings._headBone);
	auto const frontIndex = skeleton.FindBoneIndex(settings._faceMarkerBone);
	TArray<FQuat> neckRotations;
	TArray<FQuat> headRotations;
	if (neckIndex == INDEX_NONE || headIndex == INDEX_NONE || frontIndex == INDEX_NONE ||
		skeleton.GetParentIndex(neckIndex) == INDEX_NONE || skeleton.GetParentIndex(headIndex) != neckIndex ||
		!trackNames.Contains(settings._neckBone) || !trackNames.Contains(settings._headBone))
	{
		return false;
	}
	{
		// 목의 앞으로 기울어진 각도와 머리의 시선 방향을 각각 보정한다.
		auto const& reference = skeleton.GetRefBonePose();
		TArray<FTransform> referenceWorld;
		for (int32 bone = 0; bone < skeleton.GetNum(); ++bone)
		{
			auto const parent = skeleton.GetParentIndex(bone);
			referenceWorld.Add(parent == INDEX_NONE ? reference[bone] : reference[bone] * referenceWorld[parent]);
		}
		auto const faceLocal = referenceWorld[headIndex].InverseTransformVectorNoScale(
			(referenceWorld[frontIndex].GetTranslation() - referenceWorld[headIndex].GetTranslation()).GetSafeNormal());
		auto const upLocal = referenceWorld[headIndex].GetRotation().Inverse().RotateVector(FVector::UpVector);
		if (faceLocal.IsNearlyZero())
		{
			return false;
		}
		for (int32 frame = 0; frame <= frames; ++frame)
		{
			auto const time = original->GetPlayLength() * static_cast<double>(frame) / frames;
			TArray<FTransform> world;
			for (int32 bone = 0; bone <= headIndex; ++bone)
			{
				auto local = reference[bone];
				if (trackNames.Contains(skeleton.GetBoneName(bone)))
				{
					original->GetBoneTransform(local, FSkeletonPoseBoneIndex(bone), FAnimExtractContext(time), true);
				}
				auto const parent = skeleton.GetParentIndex(bone);
				world.Add(parent == INDEX_NONE ? local : local * world[parent]);
			}
			auto const face = world[headIndex].GetRotation().RotateVector(faceLocal).GetSafeNormal();
			auto const forward = FVector(face.X, face.Y, 0.0).GetSafeNormal();
			auto const neckDirection = (world[headIndex].GetTranslation() - world[neckIndex].GetTranslation()).GetSafeNormal();
			if (forward.IsNearlyZero() || neckDirection.IsNearlyZero())
			{
				return false;
			}
			auto const uprightNeck = (FVector::UpVector + forward * settings._neckForwardRatio).GetSafeNormal();
			auto const neckWorldRotation = LimitCorrection(world[neckIndex].GetRotation(),
				FQuat::FindBetweenNormals(neckDirection, uprightNeck) * world[neckIndex].GetRotation(), settings._neckCorrectionLimitDegrees);
			auto const parentRotation = world[skeleton.GetParentIndex(neckIndex)].GetRotation();
			neckRotations.Add((parentRotation.Inverse() * neckWorldRotation).GetNormalized());
			// 원본의 고개 움직임은 일부 유지하면서 시선이 깊게 내려가는 구간을 완화한다.
			auto const originalPitch = FMath::Atan2(face.Z, FVector(face.X, face.Y, 0.0).Length());
			auto const gazePitch = FMath::Clamp(originalPitch * settings._gazeMotionScale + FMath::DegreesToRadians(settings._gazeOffsetDegrees),
				FMath::DegreesToRadians(settings._minimumGazeDegrees), FMath::DegreesToRadians(settings._maximumGazeDegrees));
			auto const desiredFace = forward * FMath::Cos(gazePitch) + FVector::UpVector * FMath::Sin(gazePitch);
			auto const gazeWorldRotation = FQuat::FindBetweenNormals(face, desiredFace) * world[headIndex].GetRotation();
			// 정면 축을 중심으로 회전하여 시선의 높이·방향을 유지하면서 좌우 기울기만 조정한다.
			auto const currentUp = FVector::VectorPlaneProject(gazeWorldRotation.RotateVector(upLocal), desiredFace).GetSafeNormal();
			auto const desiredUp = FVector::VectorPlaneProject(FVector::UpVector, desiredFace).GetSafeNormal();
			auto const roll = FMath::Atan2(FVector::DotProduct(desiredFace, FVector::CrossProduct(desiredUp, currentUp)),
				FVector::DotProduct(desiredUp, currentUp));
			auto const headWorldRotation = FQuat(desiredFace, -roll * (1.0F - settings._headRollMotionScale)) * gazeWorldRotation;
			auto const originalHeadLocal = world[neckIndex].GetRotation().Inverse() * world[headIndex].GetRotation();
			headRotations.Add(LimitCorrection(originalHeadLocal, (neckWorldRotation.Inverse() * headWorldRotation).GetNormalized(), settings._headCorrectionLimitDegrees));
		}
	}
	auto& controller = original->GetController();
	controller.OpenBracket(FText::FromString(TEXT("설정에 따른 목과 머리 자세 보정")), false);
	for (auto const boneIndex : {neckIndex, headIndex})
	{
		TArray<FVector3f> positions;
		TArray<FQuat4f> rotations;
		TArray<FVector3f> scales;
		for (int32 frame = 0; frame <= frames; ++frame)
		{
			auto const time = original->GetPlayLength() * static_cast<double>(frame) / frames;
			FTransform local;
			original->GetBoneTransform(local, FSkeletonPoseBoneIndex(boneIndex), FAnimExtractContext(time), true);
			positions.Add(FVector3f(local.GetTranslation()));
			rotations.Add(FQuat4f(boneIndex == neckIndex ? neckRotations[frame] : headRotations[frame]));
			scales.Add(FVector3f(local.GetScale3D()));
		}
		controller.SetBoneTrackKeys(skeleton.GetBoneName(boneIndex), positions, rotations, scales, false);
	}
	controller.NotifyPopulated();
	controller.CloseBracket(false);
	original->MarkPackageDirty();
	return true;
}
