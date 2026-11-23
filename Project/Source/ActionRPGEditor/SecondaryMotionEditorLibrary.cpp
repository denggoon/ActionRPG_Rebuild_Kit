#include "SecondaryMotionEditorLibrary.h"
#include "AnimGraphNode_GarmentHinge.h"
#include "Components/SkeletalMeshComponent.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "SkeletalRenderPublic.h"

#include "Animation/AnimBlueprint.h"
#include "Animation/Skeleton.h"
#include "AnimGraphNode_RigidBody.h"
#include "AnimGraphNode_LocalToComponentSpace.h"
#include "AnimGraphNode_ComponentToLocalSpace.h"
#include "AnimGraphNode_Root.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/SkeletalMesh.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/PhysicsConstraintTemplate.h"
#include "PhysicsEngine/SkeletalBodySetup.h"

namespace
{
	template <typename T>
	TObjectPtr<T> AddNode(UEdGraph& graph, int32 const x)
	{
		TObjectPtr<T> const node = NewObject<T>(&graph, NAME_None, RF_Transactional);
		graph.AddNode(node, false, false);
		node->CreateNewGuid();
		node->PostPlacedNewNode();
		node->AllocateDefaultPins();
		node->NodePosX = x;
		return node;
	}

	TArray<FTransform> ComponentReference(FReferenceSkeleton const& skeleton)
	{
		auto result = skeleton.GetRefBonePose();
		for (int32 index = 0; index < result.Num(); ++index)
		{
			auto const parent = skeleton.GetParentIndex(index);
			if (parent != INDEX_NONE)
			{
				result[index] *= result[parent];
			}
		}
		return result;
	}
}

FString USecondaryMotionEditorLibrary::InspectGarmentContact(TSoftObjectPtr<USkeletalMeshComponent> const component, int32 const lod)
{
	TObjectPtr<USkeletalMeshComponent> const mesh = component.Get();
	if (!IsValid(mesh) || !IsValid(mesh->GetSkeletalMeshAsset()))
	{
		return TEXT("{}");
	}
	auto const& renderData = *mesh->GetSkeletalMeshAsset()->GetResourceForRendering();
	if (!renderData.LODRenderData.IsValidIndex(lod))
	{
		return TEXT("{}");
	}
	auto const& colors = renderData.LODRenderData[lod].StaticVertexBuffers.ColorVertexBuffer;
	auto const& data = mesh->GetCustomPrimitiveData().Data;
	if (data.Num() < 32 || colors.GetNumVertices() == 0)
	{
		return FString::Printf(TEXT("{\"color_vertices\":%u,\"contact_floats\":%d}"), colors.GetNumVertices(), data.Num());
	}
	TArray<FFinalSkinVertex> vertices;
	mesh->GetCPUSkinnedVertices(vertices, lod);
	auto const transform = mesh->GetComponentTransform();
	int32 masked = 0;
	int32 insideBefore = 0;
	int32 insideAfter = 0;
	double maxPush = 0.0;
	int32 frontFull = 0;
	int32 frontBehindBefore = 0;
	int32 frontBehindAfter = 0;
	auto const forward = FVector(data[7], data[15], data[23]).GetSafeNormal();
	auto const frontAdvance = [&data, &forward](FVector const& point, int32 const segment, FVector const& normal, FVector const& original, bool const coreOnly)
	{
		auto const index = segment * 8;
		auto const start = FVector(data[index], data[index + 1], data[index + 2]);
		auto const end = FVector(data[index + 4], data[index + 5], data[index + 6]);
		auto const radius = data[index + 3] + 1.2;
		auto const axis = end - start;
		auto const origin = point - start;
		auto const aa = axis.SizeSquared();
		auto const ad = FVector::DotProduct(axis, forward);
		auto const ao = FVector::DotProduct(axis, origin);
		auto const od = FVector::DotProduct(origin, forward);
		auto const projectedAxis = axis - forward * ad;
		auto const fraction = FMath::Clamp(FVector::DotProduct(origin - forward * od, projectedAxis) / FMath::Max(projectedAxis.SizeSquared(), 0.001), 0.0, 1.0);
		auto const projectedDelta = origin - axis * fraction;
		auto const transverse = (projectedDelta - forward * FVector::DotProduct(projectedDelta, forward)).Size();
		if (coreOnly && transverse > radius)
		{
			return 0.0;
		}
		auto const blend = FMath::Clamp((transverse - radius) / 8.0, 0.0, 1.0);
		auto const fade = 1.0 - blend * blend * (3.0 - 2.0 * blend);
		auto const a = aa - ad * ad;
		auto const b = aa * od - ao * ad;
		auto const c = aa * origin.SizeSquared() - ao * ao - radius * radius * aa;
		auto const h = b * b - a * c;
		double advance = -1.e10;
		if (a > 0.001 && h >= 0.0)
		{
			auto const t = (-b + FMath::Sqrt(h)) / a;
			auto const along = ao + t * ad;
			if (along >= 0.0 && along <= aa)
			{
				advance = t;
			}
		}
		for (auto const& endpoint : {start, end})
		{
			auto const offset = point - endpoint;
			auto const projected = FVector::DotProduct(offset, forward);
			auto const discriminant = projected * projected - offset.SizeSquared() + radius * radius;
			if (discriminant >= 0.0)
			{
				advance = FMath::Max(advance, -projected + FMath::Sqrt(discriminant));
			}
		}
		if (advance < -1.e9)
		{
			advance = FVector::DotProduct(start + axis * fraction - point, forward);
		}
		auto const depth = FVector::DotProduct(original - start, forward);
		auto const separation = 2.5 + 0.08 * depth / (1.0 + FMath::Abs(depth) / 20.0) + 0.35 * FVector::DotProduct(normal, forward);
		return FMath::Max(advance + separation, 0.0) * fade;
	};
	auto const closest = [&data](FVector const& point, int32 const segment)
	{
		auto const index = segment * 8;
		auto const start = FVector(data[index], data[index + 1], data[index + 2]);
		auto const end = FVector(data[index + 4], data[index + 5], data[index + 6]);
		auto const axis = end - start;
		auto const fraction = FMath::Clamp(FVector::DotProduct(point - start, axis) / FMath::Max(axis.SizeSquared(), 0.001), 0.0, 1.0);
		return start + axis * fraction;
	};
	for (int32 vertex = 0; vertex < vertices.Num(); ++vertex)
	{
		auto const mask = colors.VertexColor(vertex).R / 255.0;
		auto const leftWeight = FMath::Min(1.0, colors.VertexColor(vertex).G / 255.0 * 1.015);
		auto const rightWeight = FMath::Min(1.0, colors.VertexColor(vertex).B / 255.0 * 1.015);
		auto const leftFront = leftWeight >= 0.99 ? 1.0 : leftWeight;
		auto const rightFront = rightWeight >= 0.99 ? 1.0 : rightWeight;
		if (mask < 0.001)
		{
			continue;
		}
		++masked;
		auto const original = transform.TransformPosition(FVector(vertices[vertex].Position));
		auto point = original;
		auto const normal = transform.TransformVector(FVector(vertices[vertex].TangentZ.ToFVector3f())).GetSafeNormal();
		bool frontBefore = false;
		bool frontAfter = false;
		frontFull += FMath::Max(leftFront, rightFront) > 0.99 ? 1 : 0;
		bool before = false;
		for (int32 pass = 0; pass < 2; ++pass)
		{
			for (int32 segment = 0; segment < 4; ++segment)
			{
				auto const delta = point - closest(point, segment);
				auto const distance = delta.Size();
				auto const radius = data[segment * 8 + 3];
				if (distance < radius)
				{
					before = before || pass == 0;
					auto const direction = distance > 0.001 ? delta / distance : transform.TransformVector(FVector(vertices[vertex].TangentZ.ToFVector3f())).GetSafeNormal();
					point += direction * (radius - distance) * mask * (1.0 - FMath::Max(leftFront, rightFront));
				}
			}
		}
		for (int32 segment = 0; segment < 4; ++segment)
		{
			auto const frontMask = segment < 2 ? leftFront : rightFront;
			frontBefore = frontBefore || (frontMask > 0.99 && frontAdvance(original, segment, normal, original, true) > 0.1);
			point += forward * frontAdvance(point, segment, normal, original, false) * frontMask;
		}
		for (int32 segment = 0; segment < 4; ++segment)
		{
			auto const frontMask = segment < 2 ? leftFront : rightFront;
			frontAfter = frontAfter || (frontMask > 0.99 && frontAdvance(point, segment, normal, original, true) > 0.1);
		}
		frontBehindBefore += frontBefore ? 1 : 0;
		frontBehindAfter += frontAfter ? 1 : 0;
		insideBefore += before ? 1 : 0;
		bool after = false;
		for (int32 segment = 0; segment < 4; ++segment)
		{
			after = after || FVector::Distance(point, closest(point, segment)) < data[segment * 8 + 3] - 0.1;
		}
		insideAfter += after ? 1 : 0;
		maxPush = FMath::Max(maxPush, FVector::Distance(original, point));
	}
	return FString::Printf(TEXT("{\"vertices\":%d,\"masked\":%d,\"inside_before\":%d,\"inside_after\":%d,\"max_push_cm\":%.4f,\"contact_floats\":%d,\"front_full_vertices\":%d,\"front_behind_before\":%d,\"front_behind_after\":%d}"), vertices.Num(), masked, insideBefore, insideAfter, maxPush, data.Num(), frontFull, frontBehindBefore, frontBehindAfter);
}

bool USecondaryMotionEditorLibrary::ConfigurePerformanceLODs(TSoftObjectPtr<USkeletalMesh> mesh)
{
	TObjectPtr<USkeletalMesh> const target = mesh.LoadSynchronous();
	if (!IsValid(target))
	{
		return false;
	}
	if (target->GetLODNum() < 3)
	{
		return false;
	}
	for (int32 index = 0; index < 3; ++index)
	{
		auto& info = *target->GetLODInfo(index);
		info.ScreenSize.Default = index == 0 ? 0.85F : index == 1 ? 0.45F : 0.12F;
		if (index > 0)
		{
			info.ReductionSettings.BaseLOD = 0;
			info.ReductionSettings.NumOfTrianglesPercentage = index == 1 ? 0.12F : 0.025F;
			info.ReductionSettings.MaxBonesPerVertex = 8;
		}
	}
	target->MarkPackageDirty();
	return true;
}

bool USecondaryMotionEditorLibrary::ConfigureSecondaryMotion(TSoftObjectPtr<USkeletalMesh> mesh,
	TSoftObjectPtr<USkeletalMesh> original, TSoftObjectPtr<UAnimBlueprint> blueprint,
	FString const& physicsPath)
{
	TObjectPtr<USkeletalMesh> const target = mesh.LoadSynchronous();
	TObjectPtr<USkeletalMesh> const previous = original.LoadSynchronous();
	TObjectPtr<UAnimBlueprint> const animation = blueprint.LoadSynchronous();
	if (!IsValid(target) || !IsValid(previous) || !IsValid(animation) || !FPackageName::IsValidLongPackageName(physicsPath))
	{
		return false;
	}
	auto const& reference = target->GetRefSkeleton();
	auto const transforms = ComponentReference(reference);
	auto const& oldReference = previous->GetRefSkeleton();
	auto const oldTransforms = ComponentReference(oldReference);
	for (int32 index = 0; index < oldReference.GetNum(); ++index)
	{
		auto const name = oldReference.GetBoneName(index);
		auto const newIndex = reference.FindBoneIndex(name);
		if (newIndex == INDEX_NONE || !transforms[newIndex].Equals(oldTransforms[index], 0.05F))
		{
			UE_LOG(LogTemp, Error, TEXT("기존 골격의 기준 자세가 변경됨: %s"), *name.ToString());
			return false;
		}
	}
	TObjectPtr<USkeleton> const skeleton = previous->GetSkeleton();
	if (animation->TargetSkeleton != skeleton || !skeleton->MergeAllBonesToBoneTree(target))
	{
		return false;
	}
	target->SetSkeleton(skeleton);
	target->SetMaterials(previous->GetMaterials());
	skeleton->SetPreviewMesh(target);
	animation->SetPreviewMesh(target);
	TObjectPtr<UPhysicsAsset> physics = LoadObject<UPhysicsAsset>(nullptr, *physicsPath);
	if (!IsValid(physics))
	{
		physics = NewObject<UPhysicsAsset>(CreatePackage(*physicsPath),
			*FPackageName::GetLongPackageAssetName(physicsPath), RF_Public | RF_Standalone);
		FAssetRegistryModule::AssetCreated(physics);
	}
	physics->SkeletalBodySetups.Reset();
	physics->ConstraintSetup.Reset();
	physics->CollisionDisableTable.Reset();
	physics->SetPreviewMesh(target);
	TMap<FName, int32> bodies;
	for (int32 index = 0; index < reference.GetNum(); ++index)
	{
		auto const name = reference.GetBoneName(index);
		auto const text = name.ToString();
		auto const secondary = text.StartsWith(TEXT("Hair_")) || text.StartsWith(TEXT("Robe_"));
		auto const collider = name == TEXT("Head") || name == TEXT("Spine02") || name == TEXT("Hips") ||
			name == TEXT("LeftUpLeg") || name == TEXT("RightUpLeg") ||
			name == TEXT("LeftLeg") || name == TEXT("RightLeg") ||
			name == TEXT("LeftArm") || name == TEXT("RightArm") ||
			name == TEXT("LeftForeArm") || name == TEXT("RightForeArm");
		if (!secondary && !collider)
		{
			continue;
		}
		TObjectPtr<USkeletalBodySetup> const body = NewObject<USkeletalBodySetup>(physics, NAME_None, RF_Transactional);
		body->BoneName = name;
		body->PhysicsType = secondary && !text.EndsWith(TEXT("_Root")) ? PhysType_Simulated : PhysType_Kinematic;
		body->CollisionTraceFlag = CTF_UseSimpleAsComplex;
		body->DefaultInstance.LinearDamping = 4.0F;
		body->DefaultInstance.AngularDamping = 10.0F;
		body->DefaultInstance.bOverrideMass = true;
		// 탄성으로 로브의 처진 형태를 유지하고, 이동과 바람에 반응하도록 설정한다.
		// 로브 본이 안쪽으로 접히지 않도록 중력은 적용하지 않는다.
		body->DefaultInstance.bEnableGravity = !text.StartsWith(TEXT("Robe_"));
		body->DefaultInstance.SetMassOverride(text.StartsWith(TEXT("Hair_")) ? 0.025F : 0.06F, true);
		body->DefaultInstance.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		if (collider && name != TEXT("Head"))
		{
			FKSphylElem capsule;
			FVector center;
			FQuat rotation = FQuat::Identity;
			if (name == TEXT("Spine02") || name == TEXT("Hips"))
			{
				// 몸통과 다리 충돌체는 인체 본 위치에 맞춘다.
				auto const neck = reference.FindBoneIndex(TEXT("neck"));
				center = name == TEXT("Spine02")
					? FMath::Lerp(transforms[index].GetLocation(), transforms[neck].GetLocation(), 0.5F)
					: transforms[index].GetLocation();
				capsule.Radius = name == TEXT("Spine02") ? 7.0F : 8.0F;
				capsule.Length = name == TEXT("Spine02") ? 14.0F : 5.0F;
			}
			else
			{
				auto const arm = text.Contains(TEXT("Arm"));
				auto const upperLeg = name == TEXT("LeftUpLeg") || name == TEXT("RightUpLeg");
				auto const left = text.StartsWith(TEXT("Left"));
				auto const upperArm = name == TEXT("LeftArm") || name == TEXT("RightArm");
				auto const knee = reference.FindBoneIndex(arm
					? (upperArm ? (left ? TEXT("LeftForeArm") : TEXT("RightForeArm")) : (left ? TEXT("LeftHand") : TEXT("RightHand")))
					: upperLeg
					? (left ? TEXT("LeftLeg") : TEXT("RightLeg"))
					: (left ? TEXT("LeftFoot") : TEXT("RightFoot")));
				auto const line = transforms[knee].GetLocation() - transforms[index].GetLocation();
				center = transforms[index].GetLocation() + line * 0.5F;
				rotation = FQuat::FindBetweenNormals(FVector::UpVector, line.GetSafeNormal());
				capsule.Radius = arm ? (upperArm ? 4.5F : 4.0F) : upperLeg ? 6.0F : 4.5F;
				capsule.Length = FMath::Max(1.0F, static_cast<float>(line.Size()) - capsule.Radius * 2.0F);
			}
			capsule.Center = transforms[index].InverseTransformPosition(center);
			capsule.Rotation = (transforms[index].GetRotation().Inverse() * rotation).Rotator();
			body->AggGeom.SphylElems.Add(capsule);
		}
		else if (text.StartsWith(TEXT("Hair_")) && !text.EndsWith(TEXT("_Root")))
		{
			auto const nextName = text.LeftChop(2) + (text.EndsWith(TEXT("00")) ? TEXT("01") : TEXT("02"));
			auto const next = reference.FindBoneIndex(*nextName);
			auto const line = text.EndsWith(TEXT("02")) ? transforms[index].GetLocation() - transforms[reference.GetParentIndex(index)].GetLocation() : transforms[next].GetLocation() - transforms[index].GetLocation();
			FKSphylElem capsule;
			capsule.Radius = 2.0F;
			capsule.Length = FMath::Max(1.0F, static_cast<float>(line.Size()) - 4.0F);
			capsule.Center = transforms[index].InverseTransformPosition(transforms[index].GetLocation() + line * 0.5F);
			capsule.Rotation = (transforms[index].GetRotation().Inverse() * FQuat::FindBetweenNormals(FVector::UpVector, line.GetSafeNormal())).Rotator();
			body->AggGeom.SphylElems.Add(capsule);
		}
		else if (text.StartsWith(TEXT("Robe_")) && text.Contains(TEXT("_Front_")) && !text.EndsWith(TEXT("_Root")))
		{
			// 다리 본 사이를 캡슐로 감싸 옷자락 충돌을 검사한다.
			auto const nextName = text.LeftChop(2) + (text.EndsWith(TEXT("00")) ? TEXT("01") : TEXT("02"));
			auto const next = reference.FindBoneIndex(*nextName);
			auto const line = text.EndsWith(TEXT("02"))
				? transforms[index].GetLocation() - transforms[reference.GetParentIndex(index)].GetLocation()
				: transforms[next].GetLocation() - transforms[index].GetLocation();
			FKBoxElem panel;
			panel.X = 10.0F;
			panel.Y = 2.0F;
			panel.Z = static_cast<float>(line.Size());
			auto center = transforms[index].GetLocation() + line * 0.5F;
			if (text.Contains(TEXT("_Front_")))
			{
				// 관절 축은 천 표면보다 안쪽에 있다. 평상시 다리와 겹치지 않도록 표면으로 옮긴다.
				auto const left = text.Contains(TEXT("_L_"));
				auto const thigh = reference.FindBoneIndex(left ? TEXT("LeftUpLeg") : TEXT("RightUpLeg"));
				auto const knee = reference.FindBoneIndex(left ? TEXT("LeftLeg") : TEXT("RightLeg"));
				auto const closest = FMath::ClosestPointOnSegment(center,
					transforms[thigh].GetLocation(), transforms[knee].GetLocation());
				auto outward = center - closest;
				outward.Z = 0.0F;
				center += outward.GetSafeNormal() * 8.0F;
			}
			panel.Center = transforms[index].InverseTransformPosition(center);
			panel.Rotation = (transforms[index].GetRotation().Inverse() *
				FQuat::FindBetweenNormals(FVector::UpVector, line.GetSafeNormal())).Rotator();
			body->AggGeom.BoxElems.Add(panel);
		}
		else
		{
			FKSphereElem sphere;
			sphere.Radius = name == TEXT("Head") ? 7.0F : text.EndsWith(TEXT("_Root")) ? 1.0F : text.StartsWith(TEXT("Hair_")) ? 1.4F : 1.5F;
			if (name == TEXT("Head"))
			{
				sphere.Center = FVector::ZeroVector;
			}
			body->AggGeom.SphereElems.Add(sphere);
		}
		bodies.Add(name, physics->SkeletalBodySetups.Add(body));
		body->CreatePhysicsMeshes();
	}
	for (auto const& body : physics->SkeletalBodySetups)
	{
		if (body->PhysicsType != PhysType_Simulated)
		{
			continue;
		}
		auto const index = reference.FindBoneIndex(body->BoneName);
		auto const parent = reference.GetParentIndex(index);
		auto const parentName = reference.GetBoneName(parent);
		TObjectPtr<UPhysicsConstraintTemplate> const constraint = NewObject<UPhysicsConstraintTemplate>(physics, NAME_None, RF_Transactional);
		auto& instance = constraint->DefaultInstance;
		instance.JointName = body->BoneName;
		instance.ConstraintBone1 = body->BoneName;
		instance.ConstraintBone2 = parentName;
		instance.SetRefFrame(EConstraintFrame::Frame1, FTransform::Identity);
		instance.SetRefFrame(EConstraintFrame::Frame2, transforms[index].GetRelativeTransform(transforms[parent]));
		instance.SetLinearLimits(LCM_Locked, LCM_Locked, LCM_Locked, 0.0F);
		auto const hair = body->BoneName.ToString().StartsWith(TEXT("Hair_"));
		auto const front = body->BoneName.ToString().Contains(TEXT("_Front_"));
		auto const swingLimit = hair ? 20.0F : front ? 45.0F : 18.0F;
		instance.SetAngularSwing1Limit(ACM_Limited, swingLimit);
		instance.SetAngularSwing2Limit(ACM_Limited, swingLimit);
		instance.SetAngularTwistLimit(ACM_Limited, 6.0F);
		instance.SetAngularDriveMode(EAngularDriveMode::SLERP);
		instance.SetOrientationDriveSLERP(true);
		instance.SetAngularVelocityDriveSLERP(true);
		// 동작 후 기준 형태로 돌아오도록 관절 탄성을 설정한다.
		instance.SetAngularDriveParams(hair ? 60.0F : 150.0F, hair ? 8.0F : 18.0F, 0.0F);
		instance.SetAngularOrientationTarget(FQuat::Identity);
		instance.SetDisableCollision(true);
		instance.SetProjectionParams(true, 0.2F, 0.1F, 0.5F, 10.0F);
		// 저장 시 기본 프로필로 되돌아가지 않도록 생성한 관절 설정을 동기화한다.
		constraint->SetDefaultProfile(instance);
		physics->ConstraintSetup.Add(constraint);
	}
	// 작은 보조 본끼리의 충돌은 끄고 몸통과 다리에 대한 충돌만 남긴다.
	for (int32 first = 0; first < physics->SkeletalBodySetups.Num(); ++first)
	{
		for (int32 second = first + 1; second < physics->SkeletalBodySetups.Num(); ++second)
		{
			auto const a = physics->SkeletalBodySetups[first]->BoneName.ToString();
			auto const b = physics->SkeletalBodySetups[second]->BoneName.ToString();
			auto const aSecondary = a.StartsWith(TEXT("Hair_")) || a.StartsWith(TEXT("Robe_"));
			auto const bSecondary = b.StartsWith(TEXT("Hair_")) || b.StartsWith(TEXT("Robe_"));
			auto const hairPair = a.StartsWith(TEXT("Hair_")) || b.StartsWith(TEXT("Hair_"));
			auto const robePair = a.StartsWith(TEXT("Robe_")) || b.StartsWith(TEXT("Robe_"));
			auto const nonSecondary = aSecondary ? b : a;
			auto const secondaryName = aSecondary ? a : b;
			auto const sameLeg = secondaryName.Contains(TEXT("_L_"))
				? nonSecondary.StartsWith(TEXT("Left")) : nonSecondary.StartsWith(TEXT("Right"));
			auto const relevantCollision = hairPair
				? nonSecondary == TEXT("Head") || nonSecondary == TEXT("Spine02") || nonSecondary.Contains(TEXT("Arm"))
				: robePair && sameLeg && (nonSecondary == TEXT("LeftUpLeg") || nonSecondary == TEXT("RightUpLeg") ||
					(secondaryName.Contains(TEXT("_Front_")) && (nonSecondary == TEXT("LeftLeg") || nonSecondary == TEXT("RightLeg"))));
			if (aSecondary == bSecondary || a.EndsWith(TEXT("_Root")) || b.EndsWith(TEXT("_Root")) || !relevantCollision)
			{
				physics->DisableCollision(first, second);
			}
		}
	}
	physics->UpdateBodySetupIndexMap();
	physics->UpdateBoundsBodiesArray();
	physics->MarkPackageDirty();
	// 캐릭터의 이동 충돌은 캡슐이 담당하고 보조 물리는 ABP 안에서만 계산한다.
	target->SetPhysicsAsset(nullptr);
	target->MarkPackageDirty();
	skeleton->MarkPackageDirty();
	for (auto const& graph : animation->FunctionGraphs)
	{
		if (graph->GetFName() != TEXT("AnimGraph"))
		{
			continue;
		}
		TObjectPtr<UAnimGraphNode_RigidBody> rigid;
		TObjectPtr<UAnimGraphNode_Root> root;
		for (auto const& node : graph->Nodes)
		{
			if (node->IsA<UAnimGraphNode_RigidBody>())
			{
				rigid = Cast<UAnimGraphNode_RigidBody>(node);
			}
			if (node->IsA<UAnimGraphNode_Root>())
			{
				root = Cast<UAnimGraphNode_Root>(node);
			}
		}
		if (!IsValid(root))
		{
			return false;
		}
		if (!IsValid(rigid))
		{
			auto& output = *root->FindPinChecked(TEXT("Result"));
			if (output.LinkedTo.Num() != 1)
			{
				return false;
			}
			auto& source = *output.LinkedTo[0];
			auto const toComponent = AddNode<UAnimGraphNode_LocalToComponentSpace>(*graph, root->NodePosX - 600);
			rigid = AddNode<UAnimGraphNode_RigidBody>(*graph, root->NodePosX - 400);
			for (auto& pin : rigid->ShowPinForProperties)
			{
				if (pin.PropertyName == TEXT("Alpha"))
				{
					pin.bShowPin = true;
				}
			}
			rigid->ReconstructNode();
			auto const toLocal = AddNode<UAnimGraphNode_ComponentToLocalSpace>(*graph, root->NodePosX - 200);
			source.BreakLinkTo(&output);
			source.MakeLinkTo(toComponent->FindPinChecked(TEXT("LocalPose")));
			toComponent->FindPinChecked(TEXT("ComponentPose"))->MakeLinkTo(rigid->FindPinChecked(TEXT("ComponentPose")));
			rigid->FindPinChecked(TEXT("Pose"))->MakeLinkTo(toLocal->FindPinChecked(TEXT("ComponentPose")));
			toLocal->FindPinChecked(TEXT("Pose"))->MakeLinkTo(&output);
			auto const wind = AddNode<UK2Node_VariableGet>(*graph, root->NodePosX - 650);
			wind->VariableReference.SetSelfMember(TEXT("_secondaryWindForce"));
			wind->ReconstructNode();
			wind->FindPinChecked(TEXT("_secondaryWindForce"))->MakeLinkTo(rigid->FindPinChecked(TEXT("ExternalForce")));
			auto const alpha = AddNode<UK2Node_VariableGet>(*graph, root->NodePosX - 650);
			alpha->NodePosY = 150;
			alpha->VariableReference.SetSelfMember(TEXT("_secondaryMotionAlpha"));
			alpha->ReconstructNode();
			alpha->FindPinChecked(TEXT("_secondaryMotionAlpha"))->MakeLinkTo(rigid->FindPinChecked(TEXT("Alpha")));
		}
		rigid->Node.OverridePhysicsAsset = physics;
		rigid->Node.bDefaultToSkeletalMeshPhysicsAsset = false;
		rigid->Node.SimulationSpace = ESimulationSpace::ComponentSpace;
		rigid->Node.ComponentLinearAccScale = FVector::ZeroVector;
		rigid->Node.ComponentLinearVelScale = FVector::ZeroVector;
		rigid->Node.SimSpaceSettings.WorldAlpha = 0.12F;
		rigid->Node.SimSpaceSettings.VelocityScaleZ = 0.7F;
		rigid->Node.SimSpaceSettings.DampingAlpha = 0.15F;
		rigid->Node.SimSpaceSettings.MaxLinearVelocity = 700.0F;
		rigid->Node.SimSpaceSettings.MaxLinearAcceleration = 2500.0F;
		rigid->Node.SimSpaceSettings.MaxAngularVelocity = 5.0F;
		rigid->Node.SimSpaceSettings.MaxAngularAcceleration = 35.0F;
		rigid->Node.ComponentAppliedLinearAccClamp = FVector(700.0F);
		rigid->Node.bEnableWorldGeometry = false;
		rigid->Node.bUseExternalClothCollision = false;
		rigid->Node.bForceDisableCollisionBetweenConstraintBodies = true;
		rigid->Node.bClampLinearTranslationLimitToRefPose = true;
		rigid->Node.EvaluationResetTime = 0.25F;
		rigid->Node.LODThreshold = 1;
		TObjectPtr<UAnimGraphNode_GarmentHinge> hinge;
		for (auto const& node : graph->Nodes)
		{
			if (node->IsA<UAnimGraphNode_GarmentHinge>())
			{
				hinge = Cast<UAnimGraphNode_GarmentHinge>(node);
			}
		}
		if (!IsValid(hinge))
		{
			auto& source = *rigid->FindPinChecked(TEXT("Pose"));
			if (source.LinkedTo.Num() != 1)
			{
				return false;
			}
			auto& destination = *source.LinkedTo[0];
			hinge = AddNode<UAnimGraphNode_GarmentHinge>(*graph, rigid->NodePosX + 200);
			source.BreakLinkTo(&destination);
			source.MakeLinkTo(hinge->FindPinChecked(TEXT("_componentPose")));
			hinge->FindPinChecked(TEXT("Pose"))->MakeLinkTo(&destination);
		}
		hinge->_node._hips.BoneName = TEXT("Hips");
		hinge->_node._surfaceOffset = 3.0F;
		hinge->_node._legRadius = 10.0F;
		hinge->_node._hairBones.Reset();
		for (int32 strand = 0; strand < 4; ++strand)
		{
			for (int32 segment = 0; segment < 3; ++segment)
			{
				FBoneReference bone;
				bone.BoneName = FName(*FString::Printf(TEXT("Hair_%d_%02d"), strand, segment));
				hinge->_node._hairBones.Add(bone);
			}
		}
		hinge->_node._chains.Reset();
		for (auto const& side : {FString(TEXT("L")), FString(TEXT("R"))})
		{
			FGarmentHingeChain chain;
			chain._root.BoneName = FName(*(TEXT("Robe_") + side + TEXT("_Front_Root")));
			for (auto const& suffix : {TEXT("00"), TEXT("01"), TEXT("02")})
			{
				FBoneReference bone;
				bone.BoneName = FName(*(TEXT("Robe_") + side + TEXT("_Front_") + suffix));
				chain._bones.Add(bone);
			}
			auto const prefix = side == TEXT("L") ? FString(TEXT("Left")) : FString(TEXT("Right"));
			chain._thigh.BoneName = FName(*(prefix + TEXT("UpLeg")));
			chain._knee.BoneName = FName(*(prefix + TEXT("Leg")));
			chain._foot.BoneName = FName(*(prefix + TEXT("Foot")));
			hinge->_node._chains.Add(chain);
		}
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(animation);
		FKismetEditorUtilities::CompileBlueprint(animation);
		animation->MarkPackageDirty();
		return animation->Status != BS_Error;
	}
	return false;
}
