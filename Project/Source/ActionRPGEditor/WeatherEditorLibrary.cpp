#include "WeatherEditorLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraEmitterHandle.h"
#include "NiagaraSpriteRendererProperties.h"
#include "Stateless/NiagaraStatelessEmitter.h"
#include "Stateless/Modules/NiagaraStatelessModule_InitializeParticle.h"
#include "Stateless/Modules/NiagaraStatelessModule_ShapeLocation.h"
#include "Stateless/Modules/NiagaraStatelessModule_AddVelocity.h"
#include "Stateless/Modules/NiagaraStatelessModule_SolveVelocitiesAndForces.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
#include "Materials/Material.h"

bool UWeatherEditorLibrary::BuildWeatherSystem(FString const& path, bool const snow)
{
    if (!path.StartsWith(TEXT("/Game/Environment/Weather/")))
    {
        return false;
    }
    constexpr float pointLifetime = 1.0e9F;
    TObjectPtr<UNiagaraSystem> const source = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Niagara/DefaultAssets/Templates/Systems/FountainLightweight.FountainLightweight"));
    if (!IsValid(source))
    {
        return false;
    }
    TObjectPtr<UPackage> const package = CreatePackage(*path);
    package->FullyLoad();
    TObjectPtr<UNiagaraSystem> const existing = LoadObject<UNiagaraSystem>(nullptr, *path);
    TObjectPtr<UNiagaraSystem> const system = IsValid(existing) ? existing.Get() : DuplicateObject<UNiagaraSystem>(source, package, FName(*FPackageName::GetLongPackageAssetName(path)));
    system->SetFlags(RF_Public | RF_Standalone);
    system->bFixedBounds = true;
    system->SetFixedBounds(FBox(FVector(-8000,-8000,-8000), FVector(8000,8000,4000)));
    auto& parameters = system->GetExposedParameters();
    parameters.SetParameterValue<int32>(snow ? 3840 : 6300, FNiagaraVariable(FNiagaraTypeDefinition::GetIntDef(), TEXT("User.Count")), true);
    TObjectPtr<UMaterial> const material = LoadObject<UMaterial>(nullptr, TEXT("/Game/Environment/Weather/M_Precipitation.M_Precipitation"));
    FNiagaraVariable const materialParameter(FNiagaraTypeDefinition(UMaterialInterface::StaticClass()), TEXT("User.WeatherMaterial"));
    parameters.AddParameter(materialParameter);
    parameters.SetUObject(material, materialParameter);
    for (auto const& handle : system->GetEmitterHandles())
    {
        TObjectPtr<UNiagaraStatelessEmitter> const emitter = handle.GetStatelessEmitter();
        if (!IsValid(emitter))
        {
            return false;
        }
        for (auto const& module : emitter->GetModules())
        {
            module->SetIsModuleEnabled(module->IsA<UNiagaraStatelessModule_InitializeParticle>() || module->IsA<UNiagaraStatelessModule_ShapeLocation>());
        }
        TObjectPtr<UNiagaraStatelessModule_InitializeParticle> const initial = Cast<UNiagaraStatelessModule_InitializeParticle>(emitter->GetModule(UNiagaraStatelessModule_InitializeParticle::StaticClass()));
        TObjectPtr<UNiagaraStatelessModule_ShapeLocation> const shape = Cast<UNiagaraStatelessModule_ShapeLocation>(emitter->GetModule(UNiagaraStatelessModule_ShapeLocation::StaticClass()));
        TObjectPtr<UNiagaraStatelessModule_AddVelocity> const velocity = Cast<UNiagaraStatelessModule_AddVelocity>(emitter->GetModule(UNiagaraStatelessModule_AddVelocity::StaticClass()));
        if (!IsValid(initial) || !IsValid(shape) || !IsValid(velocity))
        {
            return false;
        }
        initial->LifetimeDistribution = FNiagaraDistributionRangeFloat(pointLifetime);
        if (!snow)
        {
            initial->SpriteRotationDistribution.InitConstant(0);
        }
        initial->SpriteSizeDistribution.InitConstant(snow ? FVector2f(4,4) : FVector2f(2.4F,20));
        initial->SpriteSizeDistribution.Mode = ENiagaraDistributionMode::NonUniformConstant;
        
        shape->ShapePrimitive = ENSM_ShapePrimitive::Box;
        shape->BoxSize.InitConstant(FVector3f(2800,2800,3000));
        velocity->VelocityType = ENSM_VelocityType::Linear;
        velocity->LinearVelocityDistribution.InitConstant(FVector3f(0,0,snow ? -170 : -1800));
        velocity->LinearVelocityDistribution.Mode = ENiagaraDistributionMode::NonUniformConstant;
        
        UE_LOG(LogTemp, Display, TEXT("날씨 에셋 %s · 생성 설정 %d"), *path, emitter->GetNumSpawnInfos());
        for (int32 i = 0; i < emitter->GetNumSpawnInfos(); ++i)
        {
            auto& spawn = *emitter->GetSpawnInfoByIndex(i);
            spawn.Type = ENiagaraStatelessSpawnInfoType::Burst;
            spawn.SpawnTime = 0;
            spawn.Amount.Mode = ENiagaraDistributionMode::Binding;
            spawn.Amount.ParameterBinding = FNiagaraVariableBase(FNiagaraTypeDefinition::GetIntDef(), TEXT("User.Count"));
            spawn.bLoopCountLimitEnabled = false;
            spawn.bSpawnProbabilityEnabled = false;
        }
        TArray<TObjectPtr<UNiagaraRendererProperties>> previousRenderers;
        for (auto const& renderer : emitter->GetRenderers())
        {
            previousRenderers.Add(renderer);
        }
        for (auto const& renderer : previousRenderers)
        {
            emitter->RemoveRenderer(renderer, FGuid());
        }
        TObjectPtr<UNiagaraSpriteRendererProperties> const sprite = NewObject<UNiagaraSpriteRendererProperties>(emitter);
        sprite->Material = material;
        sprite->MaterialUserParamBinding.Parameter = materialParameter;
        sprite->Alignment = ENiagaraSpriteAlignment::Unaligned;
        sprite->FacingMode = ENiagaraSpriteFacingMode::FaceCamera;
        emitter->AddRenderer(sprite, FGuid());
        TFieldPath<FStructProperty> const stateProperty = FindFProperty<FStructProperty>(emitter->GetClass(), TEXT("EmitterState"));
        stateProperty->ContainerPtrToValuePtr<FNiagaraEmitterStateData>(emitter)->LoopBehavior = ENiagaraLoopBehavior::Once;
        stateProperty->ContainerPtrToValuePtr<FNiagaraEmitterStateData>(emitter)->LoopDuration = FNiagaraDistributionRangeFloat(pointLifetime);
        TFieldPath<FBoolProperty> const deterministic = FindFProperty<FBoolProperty>(emitter->GetClass(), TEXT("bDeterministic"));
        deterministic->SetPropertyValue_InContainer(emitter, true);
        // 고정 경계는 낙하 중인 입자와 최대 바람 이동 범위를 포함한다.
        TFieldPath<FStructProperty> const boundsProperty = FindFProperty<FStructProperty>(emitter->GetClass(), TEXT("FixedBounds"));
        *boundsProperty->ContainerPtrToValuePtr<FBox>(emitter) = system->GetFixedBounds();
        emitter->PostEditChange();
    }
    system->PostEditChange();
    system->RequestCompile(true);
    system->WaitForCompilationComplete(true, false);
    FAssetRegistryModule::AssetCreated(system);
    package->MarkPackageDirty();
    FSavePackageArgs args;
    args.TopLevelFlags = RF_Public | RF_Standalone;
    return UPackage::SavePackage(package, system, *FPackageName::LongPackageNameToFilename(path, FPackageName::GetAssetPackageExtension()), args);
}


FString UWeatherEditorLibrary::InspectWeatherSystem(FString const& path)
{
    TObjectPtr<UNiagaraSystem> const system = LoadObject<UNiagaraSystem>(nullptr,*path);
    if (!IsValid(system))
    {
        return TEXT("에셋 없음");
    }
    TArray<FString> report;
    for (auto const& handle : system->GetEmitterHandles())
    {
        TObjectPtr<UNiagaraStatelessEmitter> const emitter = handle.GetStatelessEmitter();
        if (!IsValid(emitter))
        {
            continue;
        }
        TObjectPtr<UNiagaraStatelessModule_InitializeParticle> const initial = Cast<UNiagaraStatelessModule_InitializeParticle>(emitter->GetModule(UNiagaraStatelessModule_InitializeParticle::StaticClass()));
        if (IsValid(initial))
        {
            report.Add(FString::Printf(TEXT("회전 최소 %.3f · 최대 %.3f · 모드 %d"),initial->SpriteRotationDistribution.Min,initial->SpriteRotationDistribution.Max,static_cast<int32>(initial->SpriteRotationDistribution.Mode)));
        }
        for (auto const& renderer : emitter->GetRenderers())
        {
            TObjectPtr<UNiagaraSpriteRendererProperties> const sprite = Cast<UNiagaraSpriteRendererProperties>(renderer);
            if (IsValid(sprite))
            {
                report.Add(FString::Printf(TEXT("정렬 %d · 바라보기 %d"),static_cast<int32>(sprite->Alignment),static_cast<int32>(sprite->FacingMode)));
            }
        }
    }
    return FString::Join(report,TEXT("\n"));
}
