#include "CameraOcclusionVerificationComponent.h"
#include "CameraOcclusionComponent.h"
#include "TreeSilhouetteProfile.h"
#include "TestLevelCharacter.h"
#include "ScreenshotModeComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/CameraTypes.h"
#include "Engine/StaticMesh.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

void UCameraOcclusionVerificationComponent::VerifyTrees()
{
#if !UE_BUILD_SHIPPING
    auto const directory = FPaths::ProjectSavedDir()/TEXT("TreeSilhouetteVerification");
    IFileManager::Get().MakeDirectory(*directory,true);
    TObjectPtr<ATestLevelCharacter> const character = CastChecked<ATestLevelCharacter>(GetOwner());
    TObjectPtr<UCameraOcclusionComponent> const visibility = character->FindComponentByClass<UCameraOcclusionComponent>();
    TObjectPtr<UTreeSilhouetteProfile> const profile = LoadObject<UTreeSilhouetteProfile>(nullptr,TEXT("/Game/Camera/Occlusion/DA_TreeSilhouette.DA_TreeSilhouette"));
    auto const index = _captureStep/14;
    auto const phase = _captureStep%14;
    auto const record = [this](bool const passed,FString const& label)
    {
        auto const entry = MakeShared<FJsonObject>();
        entry->SetBoolField(TEXT("passed"),passed);
        entry->SetStringField(TEXT("label"),label);
        _treeChecks.Add(MakeShared<FJsonValueObject>(entry));
        UE_LOG(LogTemp,Display,TEXT("TREE_VERIFY %s = %d"),*label,passed);
    };
    if (!IsValid(profile) || profile->_shapes.Num()<4)
    {
        FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
    if (index>=6)
    {
        auto const result = MakeShared<FJsonObject>();
        bool passed = true;
        for (auto const& entry : _treeChecks)
        {
            passed &= entry->AsObject()->GetBoolField(TEXT("passed"));
        }
        result->SetBoolField(TEXT("passed"),passed);
        result->SetArrayField(TEXT("checks"),_treeChecks);
        result->SetNumberField(TEXT("cached_tree_instances"),visibility->GetTreeSilhouetteCount());
        FString json;
        FJsonSerializer::Serialize(result,TJsonWriterFactory<>::Create(&json));
        FFileHelper::SaveStringToFile(json,*(directory/TEXT("results.json")));
        GetWorld()->GetTimerManager().ClearTimer(_timer);
        FPlatformMisc::RequestExitWithStatus(false,passed ? 0 : 1);
        return;
    }
    if (phase==0)
    {
        character->GetCharacterMovement()->DisableMovement();
        character->GetMesh()->bPauseAnims = true;
        character->FindComponentByClass<UScreenshotModeComponent>()->SetScreenshotActive(true);
        auto const focus = character->GetActorLocation()+FVector(0,0,20);
        _terrainCamera = focus+FVector(-1000,0,650);
        _terrainActive = true;
        auto const& shape = profile->_shapes[FMath::Min(index,3)];
        TObjectPtr<UStaticMesh> const mesh = index==4 ? LoadObject<UStaticMesh>(nullptr,TEXT("/Game/StylizedProvencal/Meshes/SM_Bush_01.SM_Bush_01")) : shape._mesh.Get();
        auto const crown = index==4 ? mesh->GetBounds().GetBox() : shape._crown;
        auto const target = (focus+_terrainCamera)*.5;
        // 실제 나무 자원을 충돌 없는 복제본으로 배치해 잎 감지만 따로 확인한다.
        auto const scale = FMath::Clamp(550.0/FMath::Max(100.0,crown.GetSize().Z),.25,2.0);
        auto const rotation = index==2 ? FRotator(0,37,0).Quaternion() : FQuat::Identity;
        auto const scales = index==2 ? FVector(scale*.7,scale*1.2,scale) : FVector(scale);
        auto const origin = target-rotation.RotateVector(crown.GetCenter()*scales);
        _treeActor = GetWorld()->SpawnActor<AActor>();
        TObjectPtr<UStaticMeshComponent> component;
        if (index==1 || index==2 || index==5)
        {
            component = NewObject<UInstancedStaticMeshComponent>(_treeActor);
        }
        else
        {
            component = NewObject<UStaticMeshComponent>(_treeActor);
        }
        _treeActor->SetRootComponent(component);
        _treeActor->AddInstanceComponent(component);
        component->SetStaticMesh(mesh);
        component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        component->RegisterComponent();
        _treeActor->SetActorTransform(FTransform(rotation,origin,scales));
        if (TObjectPtr<UInstancedStaticMeshComponent> const instances = Cast<UInstancedStaticMeshComponent>(component);IsValid(instances))
        {
            instances->AddInstance(FTransform(FVector(0,index==5 ? -10000 : 0,0)));
            instances->AddInstance(FTransform(FVector(0,10000,0)));
        }
        visibility->Restore();
        visibility->_fadeEnabled = 0;
        visibility->_silhouetteEnabled = 1;
        visibility->_silhouetteStrength = .65F;
    }
    else if (phase==5)
    {
        record(index<4 ? visibility->GetSilhouetteAmount()>.9F : visibility->GetSilhouetteAmount()==0,FString::Printf(TEXT("종류 %d: %s"),index,index<4 ? TEXT("충돌 없는 큰 나무 잎 실루엣") : index==4 ? TEXT("낮은 덤불 제외") : TEXT("인스턴스 사이 빈 공간 제외")));
        FScreenshotRequest::RequestScreenshot(directory/FString::Printf(TEXT("On-%d.png"),index),false,false);
    }
    else if (phase==6)
    {
        visibility->_silhouetteEnabled = 0;
        visibility->UpdateVisibility(_terrainCamera,character->GetActorLocation()+FVector(0,0,20),0);
        FScreenshotRequest::RequestScreenshot(directory/FString::Printf(TEXT("Off-%d.png"),index),false,false);
    }
    else if (phase>=7 && phase<=9 && index<4)
    {
        auto const mode = phase-6;
        visibility->ApplyDisplay(static_cast<float>(mode));
        visibility->UpdateVisibility(_terrainCamera,character->GetActorLocation()+FVector(0,0,20),0);
        TObjectPtr<UStaticMeshComponent> const mesh = CastChecked<UStaticMeshComponent>(_treeActor->GetRootComponent());
        auto const& values = mesh->GetCustomPrimitiveData().Data;
        TObjectPtr<UInstancedStaticMeshComponent> const instances = Cast<UInstancedStaticMeshComponent>(mesh);
        auto const instanced = IsValid(instances);
        record(values.IsValidIndex(25) && values[24] == 1
            && values[25] == mode-1+(instanced ? 4 : 0)
            && (!instanced || (instances->PerInstanceSMCustomData.Num() == 2
                && instances->PerInstanceSMCustomData[0] == 1 && instances->PerInstanceSMCustomData[1] == 0)),
            FString::Printf(TEXT("나무 %d 방식 %d 가림 적용 및 이웃 인스턴스 보존"),index,mode));
        if (mode<3)
        {
            FScreenshotRequest::RequestScreenshot(directory/FString::Printf(TEXT("Mode-%d-%d.png"),mode,index),false,false);
        }
    }
    else if (phase==10)
    {
        if (index<4)
        {
            FScreenshotRequest::RequestScreenshot(directory/FString::Printf(TEXT("Cutout-%d.png"),index),false,false);
        }
    }
    else if (phase==11)
    {
        _treeActor->SetActorLocation(_treeActor->GetActorLocation()+FVector(0,20000,0));
        visibility->ApplyDisplay(4);
        visibility->UpdateVisibility(_terrainCamera,character->GetActorLocation()+FVector(0,0,20),0);
        if (TObjectPtr<UInstancedStaticMeshComponent> const instances = Cast<UInstancedStaticMeshComponent>(_treeActor->GetRootComponent()); IsValid(instances))
        {
            record(instances->NumCustomDataFloats == 0, TEXT("방식 전환 시 나무 인스턴스 데이터 복구"));
        }
    }
    else if (phase==13)
    {
        record(visibility->GetSilhouetteAmount()==0,FString::Printf(TEXT("종류 %d 제거 후 실루엣 해제"),index));
        _treeActor->Destroy();
    }
    ++_captureStep;
#endif
}
