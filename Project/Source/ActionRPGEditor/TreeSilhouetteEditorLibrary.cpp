#include "TreeSilhouetteEditorLibrary.h"
#include "TreeSilhouetteProfile.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "StaticMeshResources.h"
#include "EngineUtils.h"
#include "Editor.h"
#include "AssetCompilingManager.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"

int32 UTreeSilhouetteEditorLibrary::MergeTreeProfile(TSoftObjectPtr<UTreeSilhouetteProfile> const source)
{
    TObjectPtr<UTreeSilhouetteProfile> const previous = source.LoadSynchronous();
    FString const path = TEXT("/Game/Camera/Occlusion/DA_TreeSilhouette");
    TObjectPtr<UTreeSilhouetteProfile> const target = LoadObject<UTreeSilhouetteProfile>(nullptr, *path);
    if (!IsValid(previous) || !IsValid(target))
    {
        return -1;
    }
    // 이전 레벨의 나무 자료도 보관해 복구 맵의 가림 처리를 유지한다.
    for (auto const& shape : previous->_shapes)
    {
        if (!target->_shapes.ContainsByPredicate([&](FTreeSilhouetteShape const& existing) { return existing._mesh == shape._mesh; }))
        {
            target->_shapes.Add(shape);
        }
    }
    target->MarkPackageDirty();
    FSavePackageArgs args;
    args.TopLevelFlags = RF_Public | RF_Standalone;
    if (!UPackage::SavePackage(target->GetPackage(), target, *FPackageName::LongPackageNameToFilename(path, FPackageName::GetAssetPackageExtension()), args))
    {
        return -1;
    }
    return target->_shapes.Num();
}

bool UTreeSilhouetteEditorLibrary::BakeTreeProfile()
{
    if (!GEditor)
    {
        return false;
    }
    FAssetCompilingManager::Get().FinishAllCompilation();
    FString const path = TEXT("/Game/Camera/Occlusion/DA_TreeSilhouette");
    TObjectPtr<UPackage> const package = CreatePackage(*path);
    package->FullyLoad();
    TObjectPtr<UTreeSilhouetteProfile> profile = LoadObject<UTreeSilhouetteProfile>(nullptr,*(path+TEXT(".DA_TreeSilhouette")));
    if (!IsValid(profile))
    {
        profile = NewObject<UTreeSilhouetteProfile>(package,TEXT("DA_TreeSilhouette"),RF_Public|RF_Standalone);
        FAssetRegistryModule::AssetCreated(profile);
    }
    profile->_shapes.Reset();
    TSet<TObjectPtr<UStaticMesh>> visited;
    for (TActorIterator<AActor> actor(GEditor->GetEditorWorldContext().World());actor;++actor)
    {
        TArray<TObjectPtr<UStaticMeshComponent>> components;
        actor->GetComponents(components);
        for (auto const component : components)
        {
            TObjectPtr<UStaticMesh> const mesh = component->GetStaticMesh();
            if (!IsValid(mesh) || visited.Contains(mesh) || (!mesh->GetName().StartsWith(TEXT("SM_Tree")) && !component->ComponentHasTag(TEXT("CameraSilhouetteTree"))))
            {
                continue;
            }
            visited.Add(mesh);
            if (!mesh->GetRenderData() || mesh->GetRenderData()->LODResources.IsEmpty())
            {
                continue;
            }
            FBox crown(ForceInit);
            auto const& lod = mesh->GetRenderData()->LODResources[0];
            for (auto const& section : lod.Sections)
            {
                TObjectPtr<UMaterialInterface> const material = component->GetMaterial(section.MaterialIndex);
                if (!IsValid(material) || (!material->GetName().Contains(TEXT("Flora")) && !material->GetName().Contains(TEXT("Leaf")) && !material->GetName().Contains(TEXT("Leaves"))))
                {
                    continue;
                }
                for (uint32 index=section.FirstIndex;index<section.FirstIndex+section.NumTriangles*3;++index)
                {
                    crown += FVector(lod.VertexBuffers.PositionVertexBuffer.VertexPosition(lod.IndexBuffer.GetIndex(index)));
                }
            }
            if (crown.IsValid && crown.GetSize().Z>25)
            {
                profile->_shapes.Add({mesh,crown});
                UE_LOG(LogTemp,Display,TEXT("TREE_CROWN %s %s"),*mesh->GetPathName(),*crown.ToString());
            }
        }
    }
    profile->MarkPackageDirty();
    FSavePackageArgs args;
    args.TopLevelFlags = RF_Public|RF_Standalone;
    return !profile->_shapes.IsEmpty() && UPackage::SavePackage(package,profile,*FPackageName::LongPackageNameToFilename(path,FPackageName::GetAssetPackageExtension()),args);
}
