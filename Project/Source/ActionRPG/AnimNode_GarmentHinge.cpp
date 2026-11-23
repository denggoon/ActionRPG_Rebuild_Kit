#include "AnimNode_GarmentHinge.h"
#include "Animation/AnimInstanceProxy.h"
#include "WeaponGripCalibration.h"
#include "TwoBoneIK.h"

void FAnimNode_GarmentHinge::Initialize_AnyThread(FAnimationInitializeContext const& context)
{
	_componentPose.Initialize(context);
	_angles.Init(0.0F, _chains.Num());
}

void FAnimNode_GarmentHinge::CacheBones_AnyThread(FAnimationCacheBonesContext const& context)
{
	_componentPose.CacheBones(context);
	auto const& bones = context.AnimInstanceProxy->GetRequiredBones();
	_hips.Initialize(bones);
	_gripLeftArm.BoneName = TEXT("LeftArm");
	_gripLeftForeArm.BoneName = TEXT("LeftForeArm");
	_gripLeftHand.BoneName = TEXT("LeftHand");
	_gripRightHand.BoneName = TEXT("RightHand");
	_gripLeftArm.Initialize(bones);
	_gripLeftForeArm.Initialize(bones);
	_gripLeftHand.Initialize(bones);
	_gripRightHand.Initialize(bones);
	for (auto& bone : _hairBones)
	{
		bone.Initialize(bones);
	}
	for (auto& chain : _chains)
	{
		chain._root.Initialize(bones);
		chain._thigh.Initialize(bones);
		chain._knee.Initialize(bones);
		chain._foot.Initialize(bones);
		for (auto& bone : chain._bones)
		{
			bone.Initialize(bones);
		}
	}
}

void FAnimNode_GarmentHinge::Update_AnyThread(FAnimationUpdateContext const& context)
{
	GetEvaluateGraphExposedInputs().Execute(context);
	_componentPose.Update(context);
	_deltaSeconds = context.GetDeltaTime();
}

void FAnimNode_GarmentHinge::EvaluateComponentSpace_AnyThread(FComponentSpacePoseContext& output)
{
	_componentPose.EvaluateComponentSpace(output);
	auto const& bones = output.AnimInstanceProxy->GetRequiredBones();
	if (_weaponGripAlpha > UE_SMALL_NUMBER && _gripLeftArm.IsValidToEvaluate(bones) && _gripLeftForeArm.IsValidToEvaluate(bones)
		&& _gripLeftHand.IsValidToEvaluate(bones) && _gripRightHand.IsValidToEvaluate(bones))
	{
		auto const armIndex = _gripLeftArm.GetCompactPoseIndex(bones);
		auto const elbowIndex = _gripLeftForeArm.GetCompactPoseIndex(bones);
		auto const handIndex = _gripLeftHand.GetCompactPoseIndex(bones);
		auto arm = output.Pose.GetComponentSpaceTransform(armIndex);
		auto elbow = output.Pose.GetComponentSpaceTransform(elbowIndex);
		auto hand = output.Pose.GetComponentSpaceTransform(handIndex);
		auto const right = output.Pose.GetComponentSpaceTransform(_gripRightHand.GetCompactPoseIndex(bones));
		auto const axis = right.GetRotation().RotateVector(_rightGripAxis).GetSafeNormal();
		auto const palm = right.TransformPosition(_rightPalmLocal);
		auto const rotation = (FQuat::FindBetweenNormals(hand.GetRotation().RotateVector(_leftGripAxis), axis) * hand.GetRotation()).GetNormalized();
		auto const desiredPalm = palm - axis * _gripSpacing;
		auto const desiredWrist = desiredPalm - rotation.RotateVector(_leftPalmLocal * hand.GetScale3D());
		// 손 위치에 팔을 맞추되 팔 길이는 늘리지 않는다.
		auto const elbowTarget = elbow.GetLocation() + (elbow.GetLocation() - arm.GetLocation()).GetSafeNormal() * 10;
		AnimationCore::SolveTwoBoneIK(arm, elbow, hand, elbowTarget, desiredWrist, false, 1.0, 1.0);
		hand.SetRotation(rotation);
		TArray<FBoneTransform> const correctedGrip{FBoneTransform(armIndex, arm), FBoneTransform(elbowIndex, elbow), FBoneTransform(handIndex, hand)};
		output.Pose.LocalBlendCSBoneTransforms(correctedGrip, FMath::Clamp(_weaponGripAlpha, 0.0F, 1.0F));
	}
	if (!_hips.IsValidToEvaluate(bones))
	{
		return;
	}
	if (_angles.Num() != _chains.Num())
	{
		_angles.Init(0.0F, _chains.Num());
	}
	auto const hipsIndex = _hips.GetCompactPoseIndex(bones);
	auto const hipRotation = output.Pose.GetComponentSpaceTransform(hipsIndex).GetRotation();
	auto reference = bones.GetRefPoseTransform(hipsIndex);
	auto parent = bones.GetParentBoneIndex(hipsIndex);
	while (parent.GetInt() != INDEX_NONE)
	{
		reference *= bones.GetRefPoseTransform(parent);
		parent = bones.GetParentBoneIndex(parent);
	}
	auto const basis = hipRotation * reference.GetRotation().Inverse();
	auto const forward = basis.RotateVector(_forwardAxis).GetSafeNormal();
	auto const up = basis.RotateVector(FVector::UpVector).GetSafeNormal();
	auto const axis = FVector::CrossProduct(forward, up).GetSafeNormal();
	TArray<FBoneTransform> corrected;
	for (int32 chainIndex = 0; chainIndex < _chains.Num(); ++chainIndex)
	{
		auto const& chain = _chains[chainIndex];
		if (!chain._root.IsValidToEvaluate(bones) || !chain._thigh.IsValidToEvaluate(bones) ||
			!chain._knee.IsValidToEvaluate(bones) || !chain._foot.IsValidToEvaluate(bones) || chain._bones.Num() < 2)
		{
			continue;
		}
		bool valid = true;
		for (auto const& bone : chain._bones)
		{
			valid = valid && bone.IsValidToEvaluate(bones);
		}
		if (!valid)
		{
			continue;
		}
		// 허리에서 앞자락을 들어 올려 허벅지 위의 고정 구간에도 여유를 만든다.
		auto const pivot = output.Pose.GetComponentSpaceTransform(chain._root.GetCompactPoseIndex(bones)).GetLocation() + up * 12.0;
		auto const tip = output.Pose.GetComponentSpaceTransform(chain._bones.Last().GetCompactPoseIndex(bones)).GetLocation();
		auto const relative = tip - pivot;
		auto const current = FMath::RadiansToDegrees(FMath::Atan2(FVector::DotProduct(relative, forward), -FVector::DotProduct(relative, up)));
		auto const thigh = output.Pose.GetComponentSpaceTransform(chain._thigh.GetCompactPoseIndex(bones)).GetLocation();
		auto const knee = output.Pose.GetComponentSpaceTransform(chain._knee.GetCompactPoseIndex(bones)).GetLocation();
		auto const foot = output.Pose.GetComponentSpaceTransform(chain._foot.GetCompactPoseIndex(bones)).GetLocation();
		float target = 0.0F;
		for (auto const& point : {FMath::Lerp(thigh, knee, 0.5F), knee, FMath::Lerp(knee, foot, 0.5F), foot})
		{
			auto const offset = point - pivot;
			auto const height = -FVector::DotProduct(offset, up);
			if (height < -8.0 || height > relative.Size() + 10.0)
			{
				continue;
			}
			auto const distance = FVector::DotProduct(offset, forward);
			auto const length = FMath::Max(1.0, FMath::Sqrt(distance * distance + height * height));
			auto const angle = FMath::RadiansToDegrees(FMath::Atan2(distance, height) + FMath::Asin(FMath::Clamp((_legRadius - _surfaceOffset) / length, -0.99, 0.99)));
			target = FMath::Max(target, static_cast<float>(angle));
		}
		target = FMath::Clamp(target, 0.0F, _maximumAngle);
		// 접촉 순간에는 반응하고, 다리와 떨어진 뒤에는 부드럽게 돌아온다.
		_angles[chainIndex] = FMath::Max(target, FMath::FInterpTo(_angles[chainIndex], target, _deltaSeconds, 10.0F));
		auto const correction = FMath::Max(0.0F, _angles[chainIndex] - current);
		auto const rotation = FQuat(axis, FMath::DegreesToRadians(correction));
		auto moving = chain._bones;
		moving.Insert(chain._root, 0);
		for (auto const& bone : moving)
		{
			auto const index = bone.GetCompactPoseIndex(bones);
			auto transform = output.Pose.GetComponentSpaceTransform(index);
			transform.SetLocation(pivot + rotation.RotateVector(transform.GetLocation() - pivot));
			transform.SetRotation((rotation * transform.GetRotation()).GetNormalized());
			corrected.Emplace(index, transform);
		}
	}
	corrected.Sort([](auto const& first, auto const& second) { return first.BoneIndex < second.BoneIndex; });
	if (!corrected.IsEmpty())
	{
		output.Pose.LocalBlendCSBoneTransforms(corrected, 1.0F);
	}
	// 넓은 헤어 덩어리에 충돌이 몰려도 관절이 누적해서 접히거나 늘어나지 않게 한다.
	for (auto const& bone : _hairBones)
	{
		if (!bone.IsValidToEvaluate(bones))
		{
			continue;
		}
		auto const index = bone.GetCompactPoseIndex(bones);
		auto const parentIndex = bones.GetParentBoneIndex(index);
		if (parentIndex.GetInt() == INDEX_NONE)
		{
			continue;
		}
		auto const& parentTransform = output.Pose.GetComponentSpaceTransform(parentIndex);
		auto const& rest = bones.GetRefPoseTransform(index);
		auto const currentRotation = parentTransform.GetRotation().Inverse() * output.Pose.GetComponentSpaceTransform(index).GetRotation();
		auto delta = (currentRotation * rest.GetRotation().Inverse()).GetNormalized();
		if (delta.W < 0)
		{
			delta = delta * -1.0;
		}
		FVector rotationAxis;
		double angle = 0.0;
		delta.ToAxisAndAngle(rotationAxis, angle);
		auto const limited = FQuat(rotationAxis, FMath::Min(angle, FMath::DegreesToRadians(14.0)));
		auto transform = rest;
		transform.SetRotation((limited * rest.GetRotation()).GetNormalized());
		transform *= parentTransform;
		TArray<FBoneTransform> const adjustment{FBoneTransform(index, transform)};
		output.Pose.LocalBlendCSBoneTransforms(adjustment, 1.0F);
	}
}

