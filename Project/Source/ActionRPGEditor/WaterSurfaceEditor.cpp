#include "WeatherEditorLibrary.h"
#include "WaterSurfaceData.h"
#include "WaterContactProfile.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SplineMeshComponent.h"
#include "StaticMeshResources.h"
#include "Materials/MaterialInterface.h"
#include "EngineUtils.h"
#include "Editor.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"

bool UWeatherEditorLibrary::BuildWaterSurfaceData(FString const& path)
{
    if (!path.StartsWith(TEXT("/Game/Environment/Water/DA_")) || !GEditor)
    {
        return false;
    }
    TObjectPtr<UWorld> const world = GEditor->GetEditorWorldContext().World();
    if (!IsValid(world))
    {
        return false;
    }
    auto const packageName = FPackageName::ObjectPathToPackageName(path);
    TObjectPtr<UPackage> const package = CreatePackage(*packageName);
    TObjectPtr<UWaterSurfaceData> data = LoadObject<UWaterSurfaceData>(nullptr,*path);
    if (!IsValid(data))
    {
        data = NewObject<UWaterSurfaceData>(package,*FPackageName::GetLongPackageAssetName(packageName),RF_Public|RF_Standalone);
        FAssetRegistryModule::AssetCreated(data);
    }
    data->_contactProfile = LoadObject<UWaterContactProfile>(nullptr,TEXT("/Game/Environment/Water/DA_WaterContactProfile.DA_WaterContactProfile"));
    data->_triangles.Reset();
    data->_sources.Reset();
    data->_level = world->GetMapName();
    data->_effectPlane = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    data->_ringMaterial = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/Water/M_WaterImpact.M_WaterImpact"));
    data->_dropletMaterial = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/Water/M_WaterDroplet.M_WaterDroplet"));
    for (TActorIterator<AActor> actor(world);actor;++actor)
    {
        for (TObjectPtr<UActorComponent> const owned : actor->GetComponents())
        {
            TObjectPtr<UStaticMeshComponent> const component = Cast<UStaticMeshComponent>(owned);
            if (!IsValid(component))
            {
                continue;
            }
            auto water = component->ComponentHasTag(TEXT("WaterSurface")) || actor->ActorHasTag(TEXT("WaterSurface"));
            for (int32 slot=0;slot<component->GetNumMaterials();++slot)
            {
                TObjectPtr<UMaterialInterface> const material = component->GetMaterial(slot);
                water |= IsValid(material) && (material->GetName().StartsWith(TEXT("MI_Water_")) || material->GetName().StartsWith(TEXT("M_Water")));
            }
            TObjectPtr<UStaticMesh> const mesh = component->GetStaticMesh();
            if (!water || !IsValid(mesh) || !mesh->GetRenderData() || mesh->GetRenderData()->LODResources.IsEmpty())
            {
                continue;
            }
            auto const& lod = mesh->GetRenderData()->LODResources[0];
            TObjectPtr<USplineMeshComponent> const spline = Cast<USplineMeshComponent>(component);
            auto const transform = component->GetComponentTransform();
            auto const position = [&](uint32 const index)
            {
                FVector local(lod.VertexBuffers.PositionVertexBuffer.VertexPosition(index));
                if (IsValid(spline))
                {
                    auto const axis = static_cast<int32>(spline->GetForwardAxis());
                    auto const distance = local[axis];
                    local[axis] = 0;
                    local = spline->CalcSliceTransform(distance).TransformPosition(local);
                }
                return transform.TransformPosition(local);
            };
            for (int32 index=0;index+2<lod.IndexBuffer.GetNumIndices();index+=3)
            {
                FWaterSurfaceTriangle const triangle{position(lod.IndexBuffer.GetIndex(index)),position(lod.IndexBuffer.GetIndex(index+1)),position(lod.IndexBuffer.GetIndex(index+2))};
                auto const normal = FVector::CrossProduct(triangle._b-triangle._a,triangle._c-triangle._a).GetSafeNormal();
                if (FMath::Abs(normal.Z)>.5)
                {
                    data->_triangles.Add(triangle);
                }
            }
            data->_sources.Add(component->GetPathName());
        }
    }
    UE_LOG(LogTemp,Display,TEXT("수면 데이터: %d개 컴포넌트, %d개 삼각형"),data->_sources.Num(),data->_triangles.Num());
    data->MarkPackageDirty();
    FSavePackageArgs args;
    args.TopLevelFlags = RF_Public|RF_Standalone;
    auto const filename = FPackageName::LongPackageNameToFilename(packageName,FPackageName::GetAssetPackageExtension());
    return !data->_triangles.IsEmpty() && UPackage::SavePackage(package,data,*filename,args);
}
