#include "WaterInteractionComponent.h"
#include "WaterSurfaceData.h"
#include "WaterContactProfile.h"
#include "Components/InstancedStaticMeshComponent.h"

FVector2D UWaterInteractionComponent::ActionDepthResponse(float const normalizedDepth) const
{
    auto const profile = _data->_contactProfile;
    if (_settings.FindRef(TEXT("WaterDepthEnabled"))<.5F || !IsValid(profile) || !IsValid(profile->_actionRipple) || !IsValid(profile->_actionSpray))
    {
        return {1,1};
    }
    auto const depth = FMath::Clamp(normalizedDepth,0.0F,1.0F);
    auto const gain = _settings.FindRef(TEXT("WaterDepthInfluence"));
    return {FMath::Lerp(1.0F,profile->_actionRipple->GetFloatValue(depth),gain),FMath::Lerp(1.0F,profile->_actionSpray->GetFloatValue(depth),gain)};
}
void UWaterInteractionComponent::EmitSheets(FVector const& surface,FVector const& normal,FVector const& direction,int32 const kind,float const radius,float const height,float const power,float const lifetime)
{
    if (!IsValid(_sheets) || height<1)
    {
        return;
    }
    auto const quality = FMath::RoundToInt(_settings.FindRef(TEXT("WeatherQuality")));
    auto const limit = quality==0 ? 12 : quality==1 ? 24 : 48;
    auto const count = quality==0 ? 3 : kind==4 ? 8 : 5;
    auto const baseAngle = FMath::Atan2(direction.Y,direction.X);
    for (int32 index=0;index<count;++index)
    {
        auto const directional = kind==5 || kind==6;
        auto const angle = baseAngle+(directional ? FMath::Lerp(-1.0F,1.0F,float(index)/FMath::Max(1,count-1)) : 2*PI*index/count);
        FVector const radial(FMath::Cos(angle),FMath::Sin(angle),0);
        auto const tangent = FVector::CrossProduct(normal,radial).GetSafeNormal();
        auto const up = FVector::CrossProduct(radial,tangent).GetSafeNormal();
        auto const slot = _sheetCursor++%limit;
        auto const sheetHeight = height*FMath::Sqrt(FMath::Clamp(power,.1F,3.0F))*_random.FRandRange(.7F,1);
        auto const position = surface+radial*radius*.6F+up*(sheetHeight*.5F+2);
        _sheets->UpdateInstanceTransform(slot,FTransform(FRotationMatrix::MakeFromXY(tangent,up).ToQuat(),position,FVector(radius*.6F/100,sheetHeight/100,1)),true,false,true);
        _sheets->SetCustomDataValue(slot,0,_elapsed,false);
        _sheets->SetCustomDataValue(slot,1,lifetime,false);
        _sheets->SetCustomDataValue(slot,2,power,false);
        _sheets->SetCustomDataValue(slot,3,_random.FRandRange(0,20),false);
    }
    _instancesDirty = true;
}
