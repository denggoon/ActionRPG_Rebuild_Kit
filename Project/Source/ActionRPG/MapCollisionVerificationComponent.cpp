#include "MapCollisionVerificationComponent.h"
#include "TestLevelCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "PhysicsEngine/BodySetup.h"
#include "Serialization/JsonReader.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
    struct FWalkRoute
    {
        FVector _start;
        FVector _end;
    };
    // 이전 맵에서 비어 있고 새 맵의 산에 막혔던 마을 경로다.
    FWalkRoute const Routes[] = {
        {{-13200,-4200,129.54},{-12800,-4200,129.54}},
        {{-12800,-4200,129.54},{-12400,-4200,129.54}},
        {{-12000,-7000,130.32},{-12000,-6600,128.76}},
        {{-9200,-5800,25.64},{-8800,-5800,24.07}},
        {{-8139.35,-3283,23},{-8653.29,-3896.08,23}}
    };
}

UMapCollisionVerificationComponent::UMapCollisionVerificationComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UMapCollisionVerificationComponent::Record(bool const success, FString const& label)
{
    _passed &= success;
    auto const item = MakeShared<FJsonObject>();
    item->SetBoolField(TEXT("passed"), success);
    item->SetStringField(TEXT("label"), label);
    _checks.Add(MakeShared<FJsonValueObject>(item));
    UE_LOG(LogTemp, Display, TEXT("마을 충돌 검사: %s = %d"), *label, success);
}

void UMapCollisionVerificationComponent::VerifySettings()
{
    Record(GetWorld()->GetMapName().Contains(TEXT("MainSet31_MMO")), TEXT("새 메인 레벨로 실행"));
    int32 mountains = 0;
    int32 stencils = 0;
    for (TActorIterator<AActor> it(GetWorld()); it; ++it)
    {
        TObjectPtr<AActor> const actor = *it;
        TInlineComponentArray<TObjectPtr<UStaticMeshComponent>> components;
        actor->GetComponents(components);
        for (auto const& component : components)
        {
            if (actor->ActorHasTag(TEXT("TODFixtureStencil")))
            {
                ++stencils;
                Record(!actor->GetActorEnableCollision() && component->GetCollisionEnabled() == ECollisionEnabled::NoCollision,
                    TEXT("효과 복제 메시의 이동 충돌 해제"));
                Record(component->bRenderCustomDepth, TEXT("효과 복제 메시의 발광용 깊이 렌더 유지"));
            }
            if (IsValid(component->GetStaticMesh()) && component->GetStaticMesh()->GetName().Contains(TEXT("Rocky-Mountain-8K-Texture")))
            {
                ++mountains;
                Record(component->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Ignore, TEXT("산은 플레이어를 차단하지 않음"));
                Record(component->GetCollisionResponseToChannel(ECC_WorldStatic) == ECR_Block, TEXT("산의 다른 충돌 응답 유지"));
            }
        }
    }
    Record(mountains == 1 && stencils == 9, TEXT("산 1개와 효과 복제 메시 9개 확인"));
    FString routeFile;
    if (FParse::Value(FCommandLine::Get(),TEXT("CollisionRoutes="),routeFile))
    {
        FString json;
        TSharedPtr<FJsonObject> data;
        auto const loaded = FFileHelper::LoadFileToString(json,*routeFile) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json),data) && data.IsValid();
        Record(loaded,TEXT("외부 화산 이동 검증 경로 읽기"));
        if (!loaded)
        {
            return;
        }
        for (auto const& entry : data->GetArrayField(TEXT("routes")))
        {
            TArray<FVector> points;
            for (auto const& value : entry->AsObject()->GetArrayField(TEXT("points")))
            {
                auto const& xyz = value->AsArray();
                points.Emplace(xyz[0]->AsNumber(),xyz[1]->AsNumber(),xyz[2]->AsNumber());
            }
            if (points.Num() >= 2)
            {
                _paths.Add(MoveTemp(points));
                _routeNames.Add(entry->AsObject()->GetStringField(TEXT("name")));
            }
        }
        TSet<FString> expectedMeshes;
        for (auto const& value : data->GetArrayField(TEXT("meshes")))
        {
            expectedMeshes.Add(value->AsString());
        }
        TSet<TObjectPtr<UStaticMesh>> terrainMeshes;
        for (TActorIterator<AActor> it(GetWorld()); it; ++it)
        {
            TInlineComponentArray<TObjectPtr<UStaticMeshComponent>> components;
            it->GetComponents(components);
            for (auto const& component : components)
            {
                TObjectPtr<UStaticMesh> const mesh = component->GetStaticMesh();
                if (!IsValid(mesh) || !mesh->GetPathName().StartsWith(TEXT("/Game/Backgrounds/MainSet31/")))
                {
                    continue;
                }
                if (expectedMeshes.Contains(mesh->GetPathName()))
                {
                    terrainMeshes.Add(mesh);
                    Record(mesh->GetBodySetup()->CollisionTraceFlag == CTF_UseComplexAsSimple && !component->IsSimulatingPhysics(),TEXT("화산 고정 배경의 표면 기반 충돌"));
                }
            }
        }
        Record(terrainMeshes.Num() == expectedMeshes.Num(),FString::Printf(TEXT("화산 메시 %d종의 정밀 충돌 확인"),expectedMeshes.Num()));
    }
    else
    {
        for (auto const& route : Routes)
        {
            _paths.Add({route._start,route._end});
            _routeNames.Add(TEXT("마을"));
        }
    }

}

void UMapCollisionVerificationComponent::Finish()
{
    auto const result = MakeShared<FJsonObject>();
    result->SetBoolField(TEXT("passed"), _passed);
    result->SetArrayField(TEXT("checks"), _checks);
    result->SetNumberField(TEXT("routes"), _paths.Num());
    result->SetNumberField(TEXT("capsule_radius_cm"), _character->GetCapsuleComponent()->GetScaledCapsuleRadius());
    result->SetNumberField(TEXT("capsule_half_height_cm"), _character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    result->SetNumberField(TEXT("actor_scale"), _character->GetActorScale3D().X);
    FString json;
    auto const writer = TJsonWriterFactory<>::Create(&json);
    FJsonSerializer::Serialize(result, writer);
    auto const directory = FPaths::ProjectSavedDir()/TEXT("MapCollisionVerification");
    IFileManager::Get().MakeDirectory(*directory, true);
    FFileHelper::SaveStringToFile(json, *(directory/TEXT("results.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    FPlatformMisc::RequestExit(false);
}

void UMapCollisionVerificationComponent::TickComponent(float const deltaSeconds, ELevelTick const tickType, FActorComponentTickFunction* const tickFunction)
{
    Super::TickComponent(deltaSeconds, tickType, tickFunction);
#if !UE_BUILD_SHIPPING
    _elapsed += deltaSeconds;
    if (_elapsed < 4)
    {
        return;
    }
    if (!IsValid(_character))
    {
        _character = Cast<ATestLevelCharacter>(GetOwner());
        if (!IsValid(_character))
        {
            Record(false, TEXT("검사할 PC 확인"));
            Finish();
            return;
        }
        VerifySettings();
        if (_paths.IsEmpty())
        {
            Record(false,TEXT("실행할 이동 검증 경로 확인"));
            Finish();
            return;
        }
    }
    if (_route < 0)
    {
        _route = 0;
    }
    if (_route == _paths.Num())
    {
        _phaseElapsed += deltaSeconds;
        if (_phaseElapsed > .5F)
        {
            Finish();
        }
        return;
    }
    auto const& route = _paths[_route];
    auto const movement = _character->GetCharacterMovement();
    auto const height = _character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    if (_phaseElapsed == 0)
    {
        movement->StopMovementImmediately();
        _character->SetActorLocation(route[0]+FVector(0,0,height+3));
        movement->SetMovementMode(MOVE_Walking);
    }
    _phaseElapsed += deltaSeconds;
    auto const remaining = route[_waypoint]-_character->GetActorLocation();
    if (_phaseElapsed > .25F && remaining.Size2D() > 22)
    {
        // 낮은 프레임에서도 목표를 지나쳐 왕복하지 않도록 검사 입력만 도착 근처에서 줄인다.
        auto const inputScale = FMath::Clamp(static_cast<float>(remaining.Size2D()/300.0),.05F,1.0F);
        _character->AddMovementInput(FVector(remaining.X,remaining.Y,0).GetSafeNormal(),inputScale);
    }
    if (remaining.Size2D() <= 22 || _phaseElapsed > 4)
    {
        if (remaining.Size2D() <= 22 && _waypoint+1 < route.Num())
        {
            ++_waypoint;
            _phaseElapsed = .25F;
            return;
        }
        Record(remaining.Size2D() <= 22 && movement->IsMovingOnGround(), FString::Printf(TEXT("%s 경로 %d 실제 지상 이동 완료 (남은 거리 %.1fcm)"),*_routeNames[_route],_route+1,remaining.Size2D()));
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("MapCollisionVerification")/FString::Printf(TEXT("Route%d.png"),_route+1),false,false);
        movement->StopMovementImmediately();
        ++_route;
        _waypoint = 1;
        _phaseElapsed = 0;
    }
#endif
}

