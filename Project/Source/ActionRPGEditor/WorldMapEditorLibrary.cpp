#include "WorldMapEditorLibrary.h"
#include "LocalMapData.h"
#include "Editor.h"
#include "LandscapeProxy.h"
#include "EngineUtils.h"
#include "Engine/SceneCapture2D.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "RenderingThread.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
#include "ImageUtils.h"
#include "Serialization/BufferArchive.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "AssetCompilingManager.h"
#include "ShaderCompiler.h"
#include "Components/MeshComponent.h"
#include "WaterSurfaceData.h"
#include "ProceduralMeshComponent.h"
#include "Misc/ScopeExit.h"

bool UWorldMapEditorLibrary::BakeCurrentLevelMap()
{
    TObjectPtr<UWorld> const world=GEditor->GetEditorWorldContext().World();
    if (!IsValid(world))
    {
        return false;
    }
    FBox bounds(ForceInit);
    for (TActorIterator<ALandscapeProxy> actor(world);actor;++actor)
    {
        bounds+=actor->GetComponentsBoundingBox();
    }
    if (!bounds.IsValid)
    {
        return false;
    }
    TArray<TObjectPtr<UMeshComponent>> waterComponents;
    TObjectPtr<UMaterialInterface> const mapWater=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/UI/Maps/M_MapWater.M_MapWater"));
    for (TActorIterator<AActor> source(world);source;++source)
    {
        for (TObjectPtr<UActorComponent> const component : source->GetComponents())
        {
            TObjectPtr<UMeshComponent> const mesh=Cast<UMeshComponent>(component);
            if (!IsValid(mesh))
            {
                continue;
            }
            for (int32 slot=0;slot<mesh->GetNumMaterials();++slot)
            {
                TObjectPtr<UMaterialInterface> const material=mesh->GetMaterial(slot);
                if (IsValid(material) && (material->GetName().StartsWith(TEXT("MI_Water_")) || material->GetName().StartsWith(TEXT("M_Water"))))
                {
                    waterComponents.AddUnique(mesh);
                }
            }
        }
    }
    auto const level=world->GetMapName();
    TObjectPtr<UWaterSurfaceData> const surface=LoadObject<UWaterSurfaceData>(nullptr,*(TEXT("/Game/Environment/Water/DA_")+level+TEXT(".DA_")+level));
    TObjectPtr<AActor> const waterActor=world->SpawnActor<AActor>();
    if (IsValid(surface) && IsValid(mapWater))
    {
        TObjectPtr<UProceduralMeshComponent> const mesh=NewObject<UProceduralMeshComponent>(waterActor);
        waterActor->SetRootComponent(mesh);
        waterActor->AddInstanceComponent(mesh);
        mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        mesh->SetCanEverAffectNavigation(false);
        TArray<FVector> vertices;
        TArray<int32> indices;
        TArray<FVector> normals;
        for (auto const& triangle : surface->_triangles)
        {
            for (FVector const point : {triangle._a,triangle._b,triangle._c})
            {
                indices.Add(vertices.Num());
                vertices.Add(point+FVector(0,0,2));
                normals.Add(FVector::UpVector);
            }
        }
        mesh->CreateMeshSection_LinearColor(0,vertices,indices,normals,{}, {}, {},false);
        mesh->SetMaterial(0,mapWater);
        mesh->RegisterComponent();
    }
    ON_SCOPE_EXIT
    {
        waterActor->Destroy();
    };
    FAssetCompilingManager::Get().FinishAllCompilation();
    GShaderCompilingManager->FinishAllCompilation();
    world->SendAllEndOfFrameUpdates();
    FlushRenderingCommands();
    auto const center=bounds.GetCenter();
    auto const size=float(FMath::Max(bounds.GetSize().X,bounds.GetSize().Y)*1.06);
    TObjectPtr<UTextureRenderTarget2D> const target=NewObject<UTextureRenderTarget2D>();
    target->RenderTargetFormat=RTF_RGBA8;
    target->TargetGamma=2.2F;
    target->InitAutoFormat(2048,2048);
    target->UpdateResourceImmediate(true);
    TObjectPtr<ASceneCapture2D> const actor=world->SpawnActor<ASceneCapture2D>();
    actor->SetActorLocation(FVector(center.X,center.Y,bounds.Max.Z+30000));
    actor->SetActorRotation(FRotator(-90,0,0));
    TObjectPtr<USceneCaptureComponent2D> const capture=actor->GetCaptureComponent2D();
    capture->ProjectionType=ECameraProjectionMode::Orthographic;
    capture->OrthoWidth=size;
    capture->TextureTarget=target;
    if (IsValid(surface))
    {
        for (auto const& component : waterComponents)
        {
            capture->HiddenComponents.Add(component);
        }
    }
    capture->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
    capture->bCaptureEveryFrame=false;
    capture->bCaptureOnMovement=false;
    capture->ShowFlags.SetAtmosphere(false);
    capture->ShowFlags.SetFog(false);
    capture->ShowFlags.SetLighting(true);
    capture->ShowFlags.SetEyeAdaptation(false);
    capture->PostProcessSettings.bOverride_AutoExposureMethod=true;
    capture->PostProcessSettings.AutoExposureMethod=EAutoExposureMethod::AEM_Manual;
    capture->PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    capture->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure=false;
    capture->PostProcessSettings.bOverride_AutoExposureBias=true;
    capture->PostProcessSettings.AutoExposureBias=1;
    capture->CaptureScene();
    FlushRenderingCommands();
    TArray<FColor> pixels;
    TArray64<uint8> png;
    if (target->GameThread_GetRenderTargetResource()->ReadPixels(pixels))
    {
        for (auto& pixel : pixels)
        {
            pixel.A=255;
        }
        FImageUtils::PNGCompressImageArray(2048,2048,pixels,png);
        auto const directory=FPaths::ProjectDir()/TEXT("Docs/WorldMap");
        IFileManager::Get().MakeDirectory(*directory,true);
        FFileHelper::SaveArrayToFile(png,*(directory/TEXT("BakedMap.png")));
    }
    auto const texturePath=TEXT("/Game/UI/Maps/T_")+level;
    TObjectPtr<UPackage> const texturePackage=CreatePackage(*texturePath);
    texturePackage->FullyLoad();
    TObjectPtr<UTexture2D> texture=LoadObject<UTexture2D>(nullptr,*(texturePath+TEXT(".T_")+level));
    if (pixels.Num() != 2048 * 2048)
    {
        actor->Destroy();
        return false;
    }
    FAssetCompilingManager::Get().FinishAllCompilation();
    if (!IsValid(texture))
    {
        texture=NewObject<UTexture2D>(texturePackage,*(TEXT("T_")+level),RF_Public|RF_Standalone);
        FAssetRegistryModule::AssetCreated(texture);
    }
    actor->Destroy();
    if (!IsValid(texture))
    {
        return false;
    }
    texture->CompressionSettings=TC_Default;
    // 압축 작업을 시작하기 전에 소스와 결과 텍스처의 감마를 일치시킨다.
    texture->SRGB = true;
    texture->bUseLegacyGamma = false;
    texture->Source.Init(FImageView(pixels.GetData(), 2048, 2048, EGammaSpace::sRGB));
    texture->PostEditChange();
    FAssetCompilingManager::Get().FinishAllCompilation();
    FSavePackageArgs args;
    args.TopLevelFlags=RF_Public|RF_Standalone;
    if (!UPackage::SavePackage(texturePackage,texture,*FPackageName::LongPackageNameToFilename(texturePath,FPackageName::GetAssetPackageExtension()),args))
    {
        return false;
    }
    auto const path=TEXT("/Game/UI/Maps/DA_")+level;
    TObjectPtr<UPackage> const package=CreatePackage(*path);
    TObjectPtr<ULocalMapData> data=LoadObject<ULocalMapData>(nullptr,*(path+TEXT(".DA_")+level));
    if (!IsValid(data))
    {
        data=NewObject<ULocalMapData>(package,*(TEXT("DA_")+level),RF_Public|RF_Standalone);
        FAssetRegistryModule::AssetCreated(data);
    }
    data->_minimum=FVector2D(center.X-size*.5,center.Y-size*.5);
    data->_worldSize=size;
    data->_texture=texture;
    data->_minimapMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/UI/Maps/M_Minimap.M_Minimap"));
    data->MarkPackageDirty();
    UE_LOG(LogTemp,Display,TEXT("지도 생성: %s, 범위 %.1fcm, 최소 %s"),*level,size,*data->_minimum.ToString());
    return UPackage::SavePackage(package,data,*FPackageName::LongPackageNameToFilename(path,FPackageName::GetAssetPackageExtension()),args);
}
