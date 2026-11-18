#include "WeatherEditorLibrary.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimMontage.h"
#include "Materials/MaterialInterface.h"
#include "Animation/AnimTypes.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
#include "WaterContactProfile.h"
#include "AssetRegistry/AssetRegistryModule.h"

bool UWeatherEditorLibrary::BuildWaterContactProfile()
{
    FString const path = TEXT("/Game/Environment/Water/DA_WaterContactProfile");
    TObjectPtr<UPackage> const package = CreatePackage(*path);
    TObjectPtr<UWaterContactProfile> profile = LoadObject<UWaterContactProfile>(nullptr,*(path+TEXT(".DA_WaterContactProfile")));
    if (!IsValid(profile))
    {
        profile = NewObject<UWaterContactProfile>(package,TEXT("DA_WaterContactProfile"),RF_Public|RF_Standalone);
        FAssetRegistryModule::AssetCreated(profile);
    }
    profile->_soleOffset = 13.5F;
    profile->_movementResistance = NewObject<UCurveFloat>(profile);
    profile->_actionRipple = NewObject<UCurveFloat>(profile);
    profile->_actionSpray = NewObject<UCurveFloat>(profile);
    for (auto const& point : TArray<FVector2D>{{0,0},{.1F,0},{.3F,.2222F},{.55F,.5556F},{1,1}})
    {
        profile->_movementResistance->FloatCurve.AddKey(point.X,point.Y);
    }
    for (auto const& point : TArray<FVector2D>{{0,.65F},{.2F,.9F},{.55F,1.15F},{1,1.35F}})
    {
        profile->_actionRipple->FloatCurve.AddKey(point.X,point.Y);
    }
    for (auto const& point : TArray<FVector2D>{{0,.45F},{.2F,.85F},{.55F,1},{1,.8F}})
    {
        profile->_actionSpray->FloatCurve.AddKey(point.X,point.Y);
    }
    profile->_sheetMaterial = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/Water/M_WaterSheet.M_WaterSheet"));
    profile->_actions.SetNum(4);
    float const radii[]{55,85,65,70};
    float const heights[]{25,45,28,30};
    float const spreads[]{180,250,200,190};
    int32 const amounts[]{12,24,16,18};
    for (int32 index=0;index<4;++index)
    {
        auto& action = profile->_actions[index];
        action._radius = radii[index];
        action._height = heights[index];
        action._spread = spreads[index];
        action._droplets = amounts[index];
        action._lifetime = index==1 ? .9F : .7F;
    }
    profile->_depthRipple = NewObject<UCurveFloat>(profile);
    profile->_depthSpray = NewObject<UCurveFloat>(profile);
    TArray<FVector2D> const ripple{{0,.4F},{.1F,.65F},{.35F,1},{.7F,1.25F},{1,1.4F}};
    TArray<FVector2D> const spray{{0,.25F},{.1F,.7F},{.3F,1},{.6F,.7F},{1,.25F}};
    for (auto const& point : ripple)
    {
        profile->_depthRipple->FloatCurve.AddKey(point.X,point.Y);
    }
    for (auto const& point : spray)
    {
        profile->_depthSpray->FloatCurve.AddKey(point.X,point.Y);
    }
    profile->MarkPackageDirty();
    FSavePackageArgs args;
    args.TopLevelFlags = RF_Public|RF_Standalone;
    return UPackage::SavePackage(package,profile,*FPackageName::LongPackageNameToFilename(path,FPackageName::GetAssetPackageExtension()),args);
}

bool UWeatherEditorLibrary::SetWaterActionNotify(FString const& path,float const time)
{
    if (!path.StartsWith(TEXT("/Game/Characters/")))
    {
        return false;
    }
    TObjectPtr<UAnimMontage> const montage = LoadObject<UAnimMontage>(nullptr,*path);
    if (!IsValid(montage) || !FMath::IsFinite(time) || time<0 || time>=montage->GetPlayLength())
    {
        return false;
    }
    montage->Notifies.RemoveAll([](FAnimNotifyEvent const& item)
    {
        return item.NotifyName==TEXT("WaterAction");
    });
    auto& event = montage->Notifies.AddDefaulted_GetRef();
    event.NotifyName = TEXT("WaterAction");
    event.TriggerWeightThreshold = .1F;
    event.Link(montage,time);
    montage->RefreshCacheData();
    montage->MarkPackageDirty();
    FSavePackageArgs args;
    args.TopLevelFlags = RF_Public|RF_Standalone;
    return UPackage::SavePackage(montage->GetOutermost(),montage,*FPackageName::LongPackageNameToFilename(montage->GetOutermost()->GetName(),FPackageName::GetAssetPackageExtension()),args);
}

bool UWeatherEditorLibrary::SetWaterFootNotifies(FString const& path,TArray<float> const& left,TArray<float> const& right)
{
    if (!path.StartsWith(TEXT("/Game/Characters/")))
    {
        return false;
    }
    TObjectPtr<UAnimSequence> const clip = LoadObject<UAnimSequence>(nullptr,*path);
    if (!IsValid(clip) || left.IsEmpty() || right.IsEmpty())
    {
        return false;
    }
    clip->Notifies.RemoveAll([](FAnimNotifyEvent const& item)
    {
        return item.NotifyName==TEXT("WaterFootLeft") || item.NotifyName==TEXT("WaterFootRight");
    });
    int32 track = clip->AnimNotifyTracks.IndexOfByPredicate([](FAnimNotifyTrack const& item) { return item.TrackName==TEXT("WaterContact"); });
    if (track==INDEX_NONE)
    {
        track = clip->AnimNotifyTracks.AddDefaulted();
        clip->AnimNotifyTracks[track].TrackName = TEXT("WaterContact");
        clip->AnimNotifyTracks[track].TrackColor = FLinearColor(.2F,.8F,1);
    }
    for (int32 side=0;side<2;++side)
    {
        for (float const time : side==0 ? left : right)
        {
            auto& event = clip->Notifies.AddDefaulted_GetRef();
            event.NotifyName = side==0 ? TEXT("WaterFootLeft") : TEXT("WaterFootRight");
            event.TriggerWeightThreshold = .3F;
            event.TrackIndex = track;
            event.Link(clip,FMath::Clamp(time,0.0F,clip->GetPlayLength()-.001F));
        }
    }
    clip->RefreshCacheData();
    clip->MarkPackageDirty();
    FSavePackageArgs args;
    args.TopLevelFlags = RF_Public|RF_Standalone;
    auto const package = clip->GetOutermost();
    auto const filename = FPackageName::LongPackageNameToFilename(package->GetName(),FPackageName::GetAssetPackageExtension());
    return UPackage::SavePackage(package,clip,*filename,args);
}
