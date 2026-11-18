#include "CameraOcclusionVerificationComponent.h"
#include "CameraOcclusionComponent.h"
#include "TestLevelCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformMisc.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"

bool UCameraOcclusionVerificationComponent::GetTerrainCamera(FVector& location) const
{
	location = _terrainCamera;
	return _terrainActive;
}

void UCameraOcclusionVerificationComponent::CaptureRealOcclusion()
{
#if !UE_BUILD_SHIPPING
	FString requestedMesh;
	FParse::Value(FCommandLine::Get(), TEXT("RealOcclusionMesh="), requestedMesh);
	FName const targetMesh = requestedMesh.IsEmpty() ? FName(TEXT("SM_Castle_Wall")) : FName(*requestedMesh);
	auto const auditDirectory = FPaths::ProjectSavedDir() / TEXT("RealCameraOcclusion");
	auto const directory = auditDirectory / FPaths::GetCleanFilename(targetMesh.ToString());
	IFileManager::Get().MakeDirectory(*directory, true);
	TObjectPtr<ATestLevelCharacter> const character = CastChecked<ATestLevelCharacter>(GetOwner());
	TObjectPtr<UCameraOcclusionComponent> const visibility = character->FindComponentByClass<UCameraOcclusionComponent>();
	if (FParse::Param(FCommandLine::Get(), TEXT("AuditRealOcclusion")))
	{
		FString rows = TEXT("actor\tcomponent\tmesh\tprofile\tcollision\tobject_type\tvisible\theight\tmaterial\tblend\tsupported\tdecal\n");
		for (TActorIterator<AActor> actor(GetWorld()); actor; ++actor)
		{
			TArray<TObjectPtr<UStaticMeshComponent>> meshes;
			actor->GetComponents(meshes);
			for (auto const mesh : meshes)
			{
				if (!IsValid(mesh->GetStaticMesh()))
				{
					continue;
				}
				for (auto const material : mesh->GetMaterials())
				{
					if (!IsValid(material))
					{
						continue;
					}
					float support = 0;
					material->GetScalarParameterValue(FMaterialParameterInfo(TEXT("CameraOcclusionSupported")), support);
					rows += FString::Printf(TEXT("%s\t%s\t%s\t%s\t%d\t%d\t%d\t%.1f\t%s\t%d\t%.1f\t%d\n"),
						*actor->GetName(), *mesh->GetName(), *mesh->GetStaticMesh()->GetPathName(), *mesh->GetCollisionProfileName().ToString(),
						static_cast<int32>(mesh->GetCollisionEnabled()), static_cast<int32>(mesh->GetCollisionObjectType()),
						mesh->IsVisible() && !actor->IsHidden(), mesh->Bounds.BoxExtent.Z * 2, *material->GetPathName(),
						static_cast<int32>(material->GetBlendMode()), support, material->IsDeferredDecal());
				}
			}
		}
		auto const saved = FFileHelper::SaveStringToFile(rows, *(auditDirectory / TEXT("LevelMaterials.tsv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		GetWorld()->GetTimerManager().ClearTimer(_timer);
		FPlatformMisc::RequestExitWithStatus(false, saved ? 0 : 1);
		return;
	}
	if (_captureStep == 0)
	{
		if (visibility->GetDisplay() != 4.0F)
		{
			UE_LOG(LogTemp, Error, TEXT("실제 성벽 검사: 앱 시작 기본값이 실루엣이 아닙니다."));
			FPlatformMisc::RequestExitWithStatus(false, 1);
			return;
		}
		character->GetCharacterMovement()->DisableMovement();
		character->GetMesh()->bPauseAnims = true;
		TObjectPtr<UStaticMeshComponent> wall;
		for (TActorIterator<AActor> actor(GetWorld()); actor && !wall; ++actor)
		{
			TArray<TObjectPtr<UStaticMeshComponent>> meshes;
			actor->GetComponents(meshes);
			for (auto const mesh : meshes)
			{
				if (!mesh->GetStaticMesh() || mesh->GetStaticMesh()->GetFName() != targetMesh
					|| !mesh->IsVisible() || mesh->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
				{
					continue;
				}
				auto const& bounds = mesh->Bounds;
				for (int32 const sign : {-1, 1})
				{
					auto const extent = bounds.BoxExtent;
					auto const axis = extent.X < extent.Y ? FVector::ForwardVector * sign : FVector::RightVector * sign;
					auto position = bounds.Origin + axis * (FVector::DotProduct(axis.GetAbs(), extent) + 220);
					FHitResult floor;
					FCollisionQueryParams const query(SCENE_QUERY_STAT(RealOcclusionWall), true, character);
					if (!GetWorld()->LineTraceSingleByChannel(floor, position + FVector(0, 0, 500), position - FVector(0, 0, 1000), ECC_Visibility, query))
					{
						continue;
					}
					position.Z = floor.ImpactPoint.Z + character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
					auto const camera = position - axis * 1000 + FVector(0, 0, 160);
					FHitResult hit;
					if (mesh->LineTraceComponent(hit, camera, position + FVector(0, 0, 20), query))
					{
						wall = mesh;
						character->SetActorLocation(position);
						_terrainCamera = camera;
						_terrainActive = true;
						break;
					}
				}
				if (wall)
				{
					break;
				}
			}
		}
		if (!wall)
		{
			UE_LOG(LogTemp, Error, TEXT("실제 구조물 검사: %s를 통과하는 시선을 찾지 못했습니다."), *targetMesh.ToString());
			FPlatformMisc::RequestExitWithStatus(false, 1);
			return;
		}
		for (auto const material : wall->GetMaterials())
		{
			if (!IsValid(material) || material->IsDeferredDecal())
			{
				continue;
			}
			if (material->GetBlendMode() != BLEND_Masked)
			{
				UE_LOG(LogTemp, Error, TEXT("실제 성벽 재질에 마스크 렌더링이 빠졌습니다. %s"), *material->GetPathName());
				FPlatformMisc::RequestExitWithStatus(false, 1);
				return;
			}
		}
		_realOcclusionWall = wall;
		character->SetCameraSetting(TEXT("CollisionEnabled"), 0);
	}

	auto const mode = _captureStep / 2;
	if (mode > 4)
	{
		GetWorld()->GetTimerManager().ClearTimer(_timer);
		FPlatformMisc::RequestExitWithStatus(false, 0);
		return;
	}
	if (_captureStep % 2 == 0)
	{
		character->SetCameraSetting(TEXT("OcclusionDisplay"), mode);
	}
	else
	{
		if (!_realOcclusionWall.IsValid())
		{
			UE_LOG(LogTemp, Error, TEXT("실제 성벽 검사 대상이 사라졌습니다."));
			FPlatformMisc::RequestExitWithStatus(false, 1);
			return;
		}
		auto const& data = _realOcclusionWall->GetCustomPrimitiveData().Data;
		auto const masking = mode >= 1 && mode <= 3;
		auto const maskAmount = data.IsValidIndex(24) ? data[24] : 0.0F;
		if ((masking && (maskAmount < .95F || !data.IsValidIndex(25) || data[25] != mode - 1))
			|| (!masking && maskAmount != 0.0F)
			|| (mode == 4 && visibility->GetSilhouetteAmount() < .95F))
		{
			UE_LOG(LogTemp, Error, TEXT("실제 성벽 검사 방식 %d: 가림 상태가 일치하지 않습니다."), mode);
			FPlatformMisc::RequestExitWithStatus(false, 1);
			return;
		}
		UE_LOG(LogTemp, Display, TEXT("실제 성벽 검사 방식 %d %s"), mode, *visibility->GetReadout());
		FScreenshotRequest::RequestScreenshot(directory / FString::Printf(TEXT("Mode-%d.png"), mode), false, false);
	}
	++_captureStep;
#endif
}

void UCameraOcclusionVerificationComponent::CaptureTerrain()
{
#if !UE_BUILD_SHIPPING
	FString run = TEXT("SilhouetteTerrain");
	FParse::Value(FCommandLine::Get(), TEXT("SilhouetteRun="), run);
	auto const directory = FPaths::ProjectSavedDir() / FPaths::GetCleanFilename(run);
	IFileManager::Get().MakeDirectory(*directory, true);
	TObjectPtr<ATestLevelCharacter> const character = CastChecked<ATestLevelCharacter>(GetOwner());
	TObjectPtr<UCameraOcclusionComponent> const visibility = character->FindComponentByClass<UCameraOcclusionComponent>();
	if (_terrainPositions.IsEmpty())
	{
		character->GetCharacterMovement()->DisableMovement();
		character->GetMesh()->bPauseAnims = true;
		int32 structures = 0;
		for (TActorIterator<AActor> actor(GetWorld()); actor && structures < 4; ++actor)
		{
			TArray<TObjectPtr<UStaticMeshComponent>> meshes;
			actor->GetComponents(meshes);
			for (auto const mesh : meshes)
			{
				if (!mesh->GetStaticMesh() || !mesh->IsVisible() || actor->IsHidden())
				{
					continue;
				}
				auto const name = mesh->GetStaticMesh()->GetName();
				if (!name.Contains(TEXT("fortress-tower")) && !name.Contains(TEXT("corner-watchtower")))
				{
					continue;
				}
				auto const bounds = mesh->Bounds;
				for (int32 direction = 0; direction < 4; ++direction)
				{
					auto const axis = FRotator(0, direction * 90, 0).Vector();
					auto const radius = FMath::Max(bounds.BoxExtent.X, bounds.BoxExtent.Y) + 160;
					auto position = bounds.Origin + axis * radius;
					FHitResult floor;
					FCollisionQueryParams query(SCENE_QUERY_STAT(SilhouetteTerrainFloor), true, character);
					if (!GetWorld()->LineTraceSingleByChannel(floor, position + FVector(0, 0, 8000), position - FVector(0, 0, 8000), ECC_Visibility, query))
					{
						continue;
					}
					position.Z = floor.ImpactPoint.Z + character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3;
					for (int32 side : {-1, 1})
					{
						_terrainPositions.Add(position);
						_terrainCameras.Add(position + axis * (side * 900) + FVector(0, 0, 170));
						_terrainNames.Add(FString::Printf(TEXT("%s/%s/%d/%d"), *actor->GetName(), *name, direction, side));
					}
				}
				++structures;
			}
		}
	}
	int32 selected = -1;
	int32 samples = 20;
	FParse::Value(FCommandLine::Get(), TEXT("SilhouetteCase="), selected);
	FParse::Value(FCommandLine::Get(), TEXT("SilhouetteSamples="), samples);
	auto const output = _captureStep / 3;
	auto const index = selected >= 0 ? selected : output;
	auto const phase = _captureStep % 3;
	if (!_terrainPositions.IsValidIndex(index) || (selected >= 0 && output >= FMath::Clamp(samples, 1, 60)))
	{
		GetWorld()->GetTimerManager().ClearTimer(_timer);
		FPlatformMisc::RequestExitWithStatus(false, 0);
		return;
	}
	if (phase == 0)
	{
		character->SetActorLocation(_terrainPositions[index]);
		character->SetActorRotation(FRotator(0, (_terrainCameras[index] - _terrainPositions[index]).Rotation().Yaw + 135, 0));
		_terrainCamera = _terrainCameras[index];
		_terrainActive = true;
		visibility->Restore();
		visibility->_fadeEnabled = 0;
		visibility->_silhouetteEnabled = 1;
		visibility->_silhouetteStrength = .65F;
	}
	else if (phase == 1)
	{
		FScreenshotRequest::RequestScreenshot(directory / FString::Printf(TEXT("On-%02d.png"), output), false, false);
		auto const record = MakeShared<FJsonObject>();
		record->SetStringField(TEXT("name"), _terrainNames[index]);
		record->SetStringField(TEXT("position"), _terrainPositions[index].ToString());
		record->SetStringField(TEXT("camera"), _terrainCameras[index].ToString());
		record->SetNumberField(TEXT("amount"), visibility->GetSilhouetteAmount());
		FString text;
		FJsonSerializer::Serialize(record, TJsonWriterFactory<>::Create(&text));
		FFileHelper::SaveStringToFile(text, *(directory / FString::Printf(TEXT("Case-%02d.json"), output)));
		UE_LOG(LogTemp, Display, TEXT("SILHOUETTE_TERRAIN case=%d %s amount=%.3f"), index, *_terrainNames[index], visibility->GetSilhouetteAmount());
	}
	else
	{
		visibility->_silhouetteEnabled = 0;
		visibility->UpdateVisibility(_terrainCamera, character->GetActorLocation() + FVector(0, 0, 20), 0);
		FScreenshotRequest::RequestScreenshot(directory / FString::Printf(TEXT("Off-%02d.png"), output), false, false);
	}
	++_captureStep;
#endif
}
