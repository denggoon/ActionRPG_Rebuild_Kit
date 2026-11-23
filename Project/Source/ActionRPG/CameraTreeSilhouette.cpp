#include "CameraOcclusionComponent.h"
#include "TreeSilhouetteProfile.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"

void UCameraOcclusionComponent::RefreshTreeShapes()
{
    if (_clock<_treeRefreshAt)
    {
        return;
    }
    _treeRefreshAt = _clock+1;
    if (!_treeProfileAttempted)
    {
        _treeProfileAttempted = true;
        _treeProfile = LoadObject<UTreeSilhouetteProfile>(nullptr,TEXT("/Game/Camera/Occlusion/DA_TreeSilhouette.DA_TreeSilhouette"));
    }
    _treeShapes.Reset();
    if (!IsValid(_treeProfile))
    {
        return;
    }
    for (TActorIterator<AActor> actor(GetWorld());actor;++actor)
    {
        if (actor->IsHidden() || actor->ActorHasTag(TEXT("CameraOcclusionIgnore")))
        {
            continue;
        }
        TArray<TObjectPtr<UStaticMeshComponent>> components;
        actor->GetComponents(components);
        for (auto const mesh : components)
        {
            if (!mesh->IsVisible() || mesh->ComponentHasTag(TEXT("CameraOcclusionIgnore")))
            {
                continue;
            }
            int32 const shapeIndex = _treeProfile->_shapes.IndexOfByPredicate([&mesh](auto const& item)
            {
                return item._mesh==mesh->GetStaticMesh();
            });
            if (shapeIndex==INDEX_NONE)
            {
                continue;
            }
            auto const& crown = _treeProfile->_shapes[shapeIndex]._crown;
            auto const add = [this,&mesh,&crown](FTransform const& transform, int32 const instance)
            {
                if (_treeShapes.Num()<8192)
                {
                    _treeShapes.Add({mesh,crown,crown.TransformBy(transform),transform,instance});
                }
            };
            if (TObjectPtr<UInstancedStaticMeshComponent> const instances = Cast<UInstancedStaticMeshComponent>(mesh);IsValid(instances))
            {
                for (int32 index=0;index<instances->GetInstanceCount();++index)
                {
                    FTransform transform;
                    if (instances->GetInstanceTransform(index,transform,true))
                    {
                        add(transform,index);
                    }
                }
            }
            else
            {
                add(mesh->GetComponentTransform(),INDEX_NONE);
            }
        }
    }
}

bool UCameraOcclusionComponent::HitsTreeCrown(FTreeShape const& shape, FVector const& camera) const
{
    if (!shape._mesh.IsValid() || !shape._mesh->IsVisible() || shape._mesh->GetOwner()->IsHidden()
        || shape._mesh->ComponentHasTag(TEXT("CameraOcclusionIgnore"))
        || shape._mesh->GetOwner()->ActorHasTag(TEXT("CameraOcclusionIgnore")))
    {
        return false;
    }
    for (auto const& point : _visibilityPoints)
    {
        auto const rayStart = GetVisibilityRayStart(camera, point);
        // 낮은 풀이나 발끝이 가려졌을 때만으로는 나무를 변경하지 않는다.
        if (point.Z < GetOwner()->GetActorLocation().Z
            || !FMath::LineBoxIntersection(shape._world, rayStart, point, point-rayStart))
        {
            continue;
        }
        auto const start = shape._transform.InverseTransformPosition(rayStart);
        auto const end = shape._transform.InverseTransformPosition(point);
        if (FMath::LineBoxIntersection(shape._local, start, end, end-start))
        {
            return true;
        }
    }
    return false;
}

TWeakObjectPtr<UMeshComponent> UCameraOcclusionComponent::FindTreeOccluder(FVector const& camera) const
{
    for (auto const& shape : _treeShapes)
    {
        if (HitsTreeCrown(shape, camera))
        {
            return shape._mesh;
        }
    }
    return {};
}

TMap<TWeakObjectPtr<UMeshComponent>, TSet<int32>> UCameraOcclusionComponent::FindTreeFadeTargets(FVector const& camera) const
{
    TMap<TWeakObjectPtr<UMeshComponent>, TSet<int32>> result;
    for (auto const& shape : _treeShapes)
    {
        if (HitsTreeCrown(shape, camera))
        {
            result.FindOrAdd(shape._mesh).Add(shape._instance);
        }
    }
    return result;
}
