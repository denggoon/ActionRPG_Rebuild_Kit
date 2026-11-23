#include "WadingMovementComponent.h"
#include "WaterInteractionComponent.h"
#include "WaterContactProfile.h"
#include "TimeOfDayController.h"
#include "WeatherPresentationComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/ConfigCacheIni.h"
#include "EngineUtils.h"
#include "Engine/SkeletalMesh.h"

UWadingMovementComponent::UWadingMovementComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}
void UWadingMovementComponent::BeginPlay()
{
    Super::BeginPlay();
    _character = Cast<ACharacter>(GetOwner());
    _profile = LoadObject<UWaterContactProfile>(nullptr,TEXT("/Game/Environment/Water/DA_WaterContactProfile.DA_WaterContactProfile"));
    RefreshBodyReference();
    GConfig->GetBool(TEXT("WadingMovement"),TEXT("Enabled"),_enabled,GGameUserSettingsIni);
    GConfig->GetFloat(TEXT("WadingMovement"),TEXT("WaistSpeed"),_waistSpeed,GGameUserSettingsIni);
    GConfig->GetFloat(TEXT("WadingMovement"),TEXT("Transition"),_transition,GGameUserSettingsIni);
    SetTuning(_enabled,_waistSpeed,_transition,false);
}
void UWadingMovementComponent::RefreshBodyReference()
{
    if (IsValid(_character))
    {
        TObjectPtr<USkeletalMesh> const asset = _character->GetMesh()->GetSkeletalMeshAsset();
        if (IsValid(asset))
        {
            auto const& skeleton = asset->GetRefSkeleton();
            auto index = skeleton.FindBoneIndex(TEXT("Hips"));
            FTransform transform = FTransform::Identity;
            while (index!=INDEX_NONE)
            {
                transform *= skeleton.GetRefBonePose()[index];
                index = skeleton.GetParentIndex(index);
            }
            _referenceWaist = transform.GetLocation();
        }
    }
}
void UWadingMovementComponent::SetTuning(bool const enabled,float const waistSpeed,float const transition,bool const persist)
{
    _enabled = enabled;
    _waistSpeed = FMath::Clamp(waistSpeed,.3F,1.0F);
    _transition = FMath::Clamp(transition,.1F,1.0F);
    if (persist)
    {
        GConfig->SetBool(TEXT("WadingMovement"),TEXT("Enabled"),_enabled,GGameUserSettingsIni);
        GConfig->SetFloat(TEXT("WadingMovement"),TEXT("WaistSpeed"),_waistSpeed,GGameUserSettingsIni);
        GConfig->SetFloat(TEXT("WadingMovement"),TEXT("Transition"),_transition,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
}
void UWadingMovementComponent::UpdateResistance(float const deltaSeconds)
{
    if (!IsValid(_character))
    {
        return;
    }
    _lookupTime -= deltaSeconds;
    if (!_water.IsValid() && _lookupTime<=0)
    {
        _lookupTime = 1;
        for (TActorIterator<ATimeOfDayController> actor(GetWorld());actor;++actor)
        {
            if (IsValid(actor->_weather))
            {
                _water = actor->_weather->GetWaterInteraction();
                break;
            }
        }
    }
    if (!_enabled)
    {
        _speedScale = 1;
        _submerged = false;
        _depthRatio = 0;
        return;
    }
    // 도약 중에는 출발 때의 수평 저항을 유지해 수면 이탈 순간의 가속을 막는다.
    if (_character->GetCharacterMovement()->IsFalling())
    {
        return;
    }
    auto const foot = _character->GetActorLocation()-FVector(0,0,_character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    _waistHeight = FMath::Max(float(_character->GetMesh()->GetComponentTransform().TransformPosition(_referenceWaist).Z-foot.Z),_character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    FVector surface;
    FVector normal;
    auto const found = _water.IsValid() && _water->FindSurface(foot,surface,normal);
    auto const depth = found ? float(surface.Z-foot.Z) : -1000.0F;
    _submerged = found && depth>(_submerged ? -2.0F : 3.0F) && depth<_waistHeight*1.8F;
    _depthRatio = _submerged ? FMath::Clamp(depth/_waistHeight,0.0F,1.0F) : 0;
    TObjectPtr<UCurveFloat> const curve = IsValid(_profile) ? _profile->_movementResistance : nullptr;
    auto const resistance = IsValid(curve) ? curve->GetFloatValue(_depthRatio) : FMath::GetMappedRangeValueClamped(FVector2D(.1,1),FVector2D(0,1),_depthRatio);
    auto const target = _submerged ? FMath::Lerp(1.0F,_waistSpeed,FMath::Clamp(resistance,0.0F,1.0F)) : 1.0F;
    _speedScale = FMath::Lerp(_speedScale,target,1.0F-FMath::Exp(-3.0F*deltaSeconds/_transition));
}
