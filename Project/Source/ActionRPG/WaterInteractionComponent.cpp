#include "WaterInteractionComponent.h"
#include "PlayerAppearanceComponent.h"
#include "WaterSurfaceData.h"
#include "WaterContactProfile.h"
#include "Components/SkeletalMeshComponent.h"
#include "TestLevelCharacter.h"
#include "CharacterDodgeComponent.h"
#include "CharacterCombatComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"

namespace
{
    constexpr float cellSize = 400;
    constexpr int32 ringCount = 192;
    constexpr int32 dropCount = 200;
    constexpr int32 sheetCount = 48;
    FIntPoint Cell(FVector const& point)
    {
        return {static_cast<int32>(FMath::FloorToInt(point.X/cellSize)),static_cast<int32>(FMath::FloorToInt(point.Y/cellSize))};
    }
}
UWaterInteractionComponent::UWaterInteractionComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}
void UWaterInteractionComponent::BeginPlay()
{
    Super::BeginPlay();
    auto level = GetWorld()->GetMapName();
    level.RemoveFromStart(GetWorld()->StreamingLevelsPrefix);
    auto const path = TEXT("/Game/Environment/Water/DA_")+level+TEXT(".DA_")+level;
    _data = LoadObject<UWaterSurfaceData>(nullptr,*path);
    if (!IsValid(_data))
    {
        return;
    }
    BuildGrid();
    TObjectPtr<UStaticMesh> const plane = _data->_effectPlane;
    TObjectPtr<UMaterialInterface> const ring = _data->_ringMaterial;
    TObjectPtr<UMaterialInterface> const drop = _data->_dropletMaterial;
    if (!IsValid(plane) || !IsValid(ring) || !IsValid(drop))
    {
        return;
    }
    _ringMaterial = UMaterialInstanceDynamic::Create(ring,this);
    _dropMaterial = UMaterialInstanceDynamic::Create(drop,this);
    for (int32 kind=0;kind<2;++kind)
    {
        TObjectPtr<UInstancedStaticMeshComponent> const effect = NewObject<UInstancedStaticMeshComponent>(GetOwner());
        GetOwner()->AddInstanceComponent(effect);
        effect->SetStaticMesh(plane);
        effect->SetMaterial(0,kind==0 ? _ringMaterial : _dropMaterial);
        effect->SetMobility(EComponentMobility::Movable);
        effect->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        effect->SetGenerateOverlapEvents(false);
        effect->SetCanEverAffectNavigation(false);
        effect->SetCastShadow(false);
        effect->SetTranslucentSortPriority(kind==0 ? 10 : 11);
        effect->SetRenderCustomDepth(false);
        effect->SetCullDistances(0,6000);
        effect->NumCustomDataFloats = kind==0 ? 4 : 5;
        effect->RegisterComponent();
        for (int32 index=0;index<(kind==0 ? ringCount : dropCount);++index)
        {
            effect->AddInstance(FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector));
        }
        if (kind==0)
        {
            _rings = effect;
        }
        else
        {
            _droplets = effect;
        }
    }
    _drops.SetNum(dropCount);
    if (IsValid(_data->_contactProfile) && IsValid(_data->_contactProfile->_sheetMaterial))
    {
        _sheetMaterial = UMaterialInstanceDynamic::Create(_data->_contactProfile->_sheetMaterial,this);
        _sheets = NewObject<UInstancedStaticMeshComponent>(GetOwner());
        GetOwner()->AddInstanceComponent(_sheets);
        _sheets->SetStaticMesh(plane);
        _sheets->SetMaterial(0,_sheetMaterial);
        _sheets->SetMobility(EComponentMobility::Movable);
        _sheets->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        _sheets->SetGenerateOverlapEvents(false);
        _sheets->SetCanEverAffectNavigation(false);
        _sheets->SetCastShadow(false);
        _sheets->SetRenderCustomDepth(false);
        _sheets->SetTranslucentSortPriority(11);
        _sheets->SetCullDistances(0,6000);
        _sheets->NumCustomDataFloats = 4;
        _sheets->RegisterComponent();
        for (int32 index=0;index<sheetCount;++index)
        {
            _sheets->AddInstance(FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector));
        }
    }
}
bool UWaterInteractionComponent::IsReady() const
{
    return IsValid(_data) && !_grid.IsEmpty() && IsValid(_ringMaterial) && IsValid(_rings) && IsValid(_droplets);
}
void UWaterInteractionComponent::TickComponent(float const deltaSeconds,ELevelTick const tickType,FActorComponentTickFunction* const tickFunction)
{
    Super::TickComponent(deltaSeconds,tickType,tickFunction);
    if (!IsReady() || _settings.FindRef(TEXT("WaterEnabled"))<.5F)
    {
        _pendingFeet.Reset();
        _pendingAction = false;
        return;
    }
    if (!IsValid(_character))
    {
        _character = UGameplayStatics::GetPlayerCharacter(this,0);
        if (IsValid(_character))
        {
            AddTickPrerequisiteComponent(_character->GetMesh());
        }
    }
    if (!IsValid(_character))
    {
        return;
    }
    // 애니메이션 알림을 모은 뒤 최종 포즈의 발 위치를 읽는다.
    UpdateCharacter(deltaSeconds);
    ProcessFootContacts();
    if (_instancesDirty)
    {
        _rings->MarkRenderStateDirty();
        _droplets->MarkRenderStateDirty();
        if (IsValid(_sheets))
        {
            _sheets->MarkRenderStateDirty();
        }
        _instancesDirty = false;
    }
}
void UWaterInteractionComponent::QueueFootContact(int32 const side)
{
    if (side>=0 && side<2)
    {
        ++_footNotifyCount;
        _footNotifyTime[side] = GetWorld()->GetTimeSeconds();
        _pendingFeet.AddUnique(side);
    }
}
FVector UWaterInteractionComponent::FootPosition(int32 const side) const
{
    auto const profile = _data->_contactProfile;
    auto const name = IsValid(profile) ? (side==0 ? profile->_leftFoot : profile->_rightFoot) : FName(side==0 ? TEXT("LeftFoot") : TEXT("RightFoot"));
    auto const mesh = _character->GetMesh();
    auto const appearance = _character->FindComponentByClass<UPlayerAppearanceComponent>();
    auto const fallback = IsValid(profile) ? profile->_soleOffset : 4.0F;
    auto const offset = (IsValid(appearance) ? appearance->GetSoleOffset(fallback) : fallback)*mesh->GetComponentScale().GetAbsMax();
    return mesh->GetSocketLocation(name)-FVector(0,0,offset);
}
float UWaterInteractionComponent::LegLength() const
{
    if (!IsValid(_character))
    {
        return 90;
    }
    auto const mesh = _character->GetMesh();
    return FMath::Max(20.0F,float(FVector::Distance(mesh->GetSocketLocation(TEXT("LeftUpLeg")),mesh->GetSocketLocation(TEXT("LeftLeg")))+FVector::Distance(mesh->GetSocketLocation(TEXT("LeftLeg")),mesh->GetSocketLocation(TEXT("LeftFoot")))));
}
FVector2D UWaterInteractionComponent::DepthResponse(float const normalizedDepth) const
{
    auto const profile = _data->_contactProfile;
    if (_settings.FindRef(TEXT("WaterDepthEnabled"))<.5F || !IsValid(profile) || !IsValid(profile->_depthRipple) || !IsValid(profile->_depthSpray))
    {
        return {1,1};
    }
    auto const depth = FMath::Clamp(normalizedDepth,0.0F,1.0F);
    auto const gain = _settings.FindRef(TEXT("WaterDepthInfluence"));
    return {FMath::Lerp(1.0F,profile->_depthRipple->GetFloatValue(depth),gain),FMath::Lerp(1.0F,profile->_depthSpray->GetFloatValue(depth),gain)};
}
void UWaterInteractionComponent::ProcessFootContacts()
{
    for (int32 const side : _pendingFeet)
    {
        if (_settings.FindRef(TEXT("WaterCharacter"))<.5F || _character->GetCharacterMovement()->IsFalling() || _character->GetVelocity().Size2D()<10 || _elapsed<_footCooldown[side] || _wasDodge || _wasAttack)
        {
            continue;
        }
        auto const foot = FootPosition(side);
        FVector surface;
        FVector normal;
        if (!FindSurface(foot,surface,normal))
        {
            continue;
        }
        auto const depth = float(surface.Z-foot.Z);
        auto const leg = LegLength();
        if (depth< -8 || depth>leg*1.2F)
        {
            continue;
        }
        _eventDepthResponse = DepthResponse(FMath::Max(0.0F,depth)/leg);
        if (Emit(foot,2,FMath::Clamp(float(_character->GetVelocity().Size2D()/leg)/3.0F,.35F,1.3F)))
        {
            _footCooldown[side] = _elapsed+.14F;
#if !UE_BUILD_SHIPPING
            if (_footSamples.Num()<64)
            {
                _footSamples.Add({foot,surface,depth,leg,float(GetWorld()->GetTimeSeconds()-_footNotifyTime[side]),side});
            }
#endif
        }
    }
    _pendingFeet.Reset();
}
void UWaterInteractionComponent::BuildGrid()
{
    _grid.Reset();
    for (int32 index=0;index<_data->_triangles.Num();++index)
    {
        auto const& triangle = _data->_triangles[index];
        auto const minimum = Cell(triangle._a.ComponentMin(triangle._b).ComponentMin(triangle._c));
        auto const maximum = Cell(triangle._a.ComponentMax(triangle._b).ComponentMax(triangle._c));
        // 잘못 생성된 거대 삼각형이 셀 수를 무한히 늘리지 않게 한다.
        if (maximum.X-minimum.X>128 || maximum.Y-minimum.Y>128)
        {
            continue;
        }
        for (int32 x=minimum.X;x<=maximum.X;++x)
        {
            for (int32 y=minimum.Y;y<=maximum.Y;++y)
            {
                _grid.FindOrAdd(FIntPoint(x,y)).Add(index);
            }
        }
    }
}
bool UWaterInteractionComponent::FindSurface(FVector const& point, FVector& surface, FVector& normal) const
{
    auto const cell = Cell(point);
    if (!_grid.Contains(cell))
    {
        return false;
    }
    bool hit = false;
    double height = -DBL_MAX;
    for (int32 const index : _grid[cell])
    {
        auto const& t = _data->_triangles[index];
        auto const ab = FVector2D(t._b-t._a);
        auto const ac = FVector2D(t._c-t._a);
        auto const ap = FVector2D(point-t._a);
        auto const divisor = ab.X*ac.Y-ab.Y*ac.X;
        if (FMath::Abs(divisor)<.001)
        {
            continue;
        }
        auto const u = (ap.X*ac.Y-ap.Y*ac.X)/divisor;
        auto const v = (ab.X*ap.Y-ab.Y*ap.X)/divisor;
        auto const z = t._a.Z+u*(t._b.Z-t._a.Z)+v*(t._c.Z-t._a.Z);
        if (u>=-.00001 && v>=-.00001 && u+v<=1.00001 && z>height)
        {
            height = z;
            surface = FVector(point.X,point.Y,z);
            normal = FVector::CrossProduct(t._b-t._a,t._c-t._a).GetSafeNormal();
            if (normal.Z<0)
            {
                normal *= -1;
            }
            hit = true;
        }
    }
    return hit;
}
bool UWaterInteractionComponent::Exposed(FVector const& surface) const
{
    FHitResult hit;
    FCollisionQueryParams params(SCENE_QUERY_STAT(WaterExposure),true);
    if (IsValid(_character))
    {
        params.AddIgnoredActor(_character);
    }
    auto const above = _settings.FindRef(TEXT("WeatherShelter"))>.5F ? 2000.0F : 120.0F;
    return !GetWorld()->LineTraceSingleByChannel(hit,surface+FVector(0,0,above),surface+FVector(0,0,3),ECC_Visibility,params);
}
bool UWaterInteractionComponent::Emit(FVector const& point, int32 const kind, float const strength)
{
    if (!IsReady() || _settings.FindRef(TEXT("WaterEnabled"))<.5F || kind<0 || kind>7 || (kind>=2 && _settings.FindRef(TEXT("WaterCharacter"))<.5F))
    {
        return false;
    }
    FVector surface;
    FVector normal;
    if (!FindSurface(point,surface,normal) || (kind<2 && !Exposed(surface)))
    {
        return false;
    }
    auto const power = FMath::Clamp(strength*(kind>=2 ? _settings.FindRef(TEXT("WaterSplash")) : 1),0.0F,3.0F);
    if (power<=.001F)
    {
        return false;
    }
    auto const response = kind==2 ? _eventDepthResponse : kind>=3 ? ActionDepthResponse(_contactDepth/LegLength()) : FVector2D(1,1);
    auto const gait = IsValid(_character) ? FMath::Clamp(float(_character->GetVelocity().Size2D()/LegLength()-1.5)/3.5F,0.0F,1.0F) : 0.0F;
    auto const profile = _data->_contactProfile;
    auto const walkRadius = IsValid(profile) ? profile->_walkRadius : 18.0F;
    auto const runRadius = IsValid(profile) ? profile->_runRadius : 28.0F;
    auto const actionGain = kind==2 ? _settings.FindRef(TEXT("WaterFootStrength")) : kind==4 ? _settings.FindRef(TEXT("WaterLandingStrength")) : kind==3 ? _settings.FindRef(TEXT("WaterJumpStrength")) : kind==5 ? _settings.FindRef(TEXT("WaterDodgeStrength")) : kind==6 ? _settings.FindRef(TEXT("WaterAttackStrength")) : 1.0F;
    if (actionGain<=.001F)
    {
        return false;
    }
    FWaterActionStyle action = IsValid(profile) && profile->_actions.IsValidIndex(kind-3) ? profile->_actions[kind-3] : FWaterActionStyle();
    if (kind==7)
    {
        action._radius = 50;
        action._height = 0;
        action._droplets = 0;
    }
    auto const bodyScale = FMath::Clamp(LegLength()/90.0F,.5F,2.0F);
    auto const radius = (kind>=3 ? action._radius*bodyScale : kind==0 ? 20.0F : kind==1 ? 12.0F : kind==2 ? FMath::Lerp(walkRadius,runRadius,gait) : 30.0F)*_settings.FindRef(TEXT("WaterRippleSize"))*FMath::Sqrt(FMath::Max(.1F,power*actionGain))*response.X;
    auto const spray = float(response.Y)*FMath::Sqrt(actionGain);
    auto const direction = IsValid(_character) ? (kind==5 && !_character->GetVelocity().IsNearlyZero() ? _character->GetVelocity().GetSafeNormal2D() : _character->GetActorForwardVector().GetSafeNormal2D()) : FVector::ForwardVector;
    auto const lifetime = _settings.FindRef(TEXT("WaterLifetime"))*(kind<2 ? .8F : 1.0F);
    auto const quality = FMath::RoundToInt(_settings.FindRef(TEXT("WeatherQuality")));
    auto const ringLimit = quality==0 ? 64 : quality==1 ? 128 : ringCount;
    auto const slot = _ringCursor++%ringLimit;
    _rings->UpdateInstanceTransform(slot,FTransform(FRotationMatrix::MakeFromXZ(direction,normal).ToQuat(),surface+normal*2,FVector(radius*2/100,radius*2/100,1)),true,false,true);
    _rings->SetCustomDataValue(slot,0,_elapsed,false);
    _rings->SetCustomDataValue(slot,1,lifetime,false);
    _rings->SetCustomDataValue(slot,2,float(kind),false);
    _rings->SetCustomDataValue(slot,3,power,false);
    _instancesDirty = true;
    _effectsVisible = true;
    ++_counts[kind];
    auto const baseAmount = kind==1 ? 0 : kind==0 ? (_random.FRand()<.2F ? 1 : 0) : kind>=3 ? action._droplets : kind==2 ? 4+FMath::RoundToInt(gait*3) : 6;
    auto const amount = FMath::Clamp(FMath::RoundToInt(baseAmount*(kind>=2 ? spray : 1)),0,24);
    auto const dropletLimit = quality==0 ? 60 : quality==1 ? 120 : dropCount;
    for (int32 index=0;index<amount;++index)
    {
        auto const dropletIndex = _dropCursor++%dropletLimit;
        auto& droplet = _drops[dropletIndex];
        auto const angle = kind==5 || kind==6 ? FMath::Atan2(direction.Y,direction.X)+_random.FRandRange(-.9F,.9F) : _random.FRandRange(0,2*PI);
        auto const horizontal = _random.FRandRange(25,kind>=3 ? action._spread*bodyScale : kind==2 ? 65 : 90)*FMath::Sqrt(power)*spray;
        droplet._position = surface+normal*4;
        droplet._velocity = FVector(FMath::Cos(angle)*horizontal,FMath::Sin(angle)*horizontal,_random.FRandRange(kind==2 ? 45 : 90,kind>=3 ? FMath::Sqrt(1960.0F*action._height*bodyScale) : kind==2 ? 130 : 180)*FMath::Sqrt(power)*spray);
        droplet._age = 0;
        droplet._lifetime = _random.FRandRange(.25F,.65F);
        droplet._radius = _random.FRandRange(.8F,kind==4 ? 2.8F : 1.8F)*FMath::Sqrt(power);
        TObjectPtr<APlayerCameraManager> const camera = UGameplayStatics::GetPlayerCameraManager(this,0);
        auto const facing = IsValid(camera) ? (camera->GetCameraLocation()-surface).GetSafeNormal() : FVector::UpVector;
        auto const scale = droplet._radius*2/100;
        _droplets->UpdateInstanceTransform(dropletIndex,FTransform(FRotationMatrix::MakeFromZ(facing).ToQuat(),droplet._position,FVector(scale)),true,false,true);
        _droplets->SetCustomDataValue(dropletIndex,0,_elapsed,false);
        _droplets->SetCustomDataValue(dropletIndex,1,droplet._lifetime,false);
        _droplets->SetCustomDataValue(dropletIndex,2,droplet._velocity.X,false);
        _droplets->SetCustomDataValue(dropletIndex,3,droplet._velocity.Y,false);
        _droplets->SetCustomDataValue(dropletIndex,4,droplet._velocity.Z,false);
    }
    if (kind>=3)
    {
        EmitSheets(surface,normal,direction,kind,radius,action._height*bodyScale*spray,power*actionGain,action._lifetime);
#if !UE_BUILD_SHIPPING
        if (_actionSamples.Num()<128)
        {
            _actionSamples.Add({kind,float(radius),amount,_contactDepth,direction});
        }
#endif
    }
    return true;
}
void UWaterInteractionComponent::ClearEffects()
{
    if (!_effectsVisible)
    {
        return;
    }
    for (int32 index=0;index<ringCount;++index)
    {
        _rings->UpdateInstanceTransform(index,FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector),false,false,true);
    }
    for (int32 index=0;index<dropCount;++index)
    {
        _drops[index]._age = 10;
        _droplets->UpdateInstanceTransform(index,FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector),false,false,true);
    }
    _rings->MarkRenderStateDirty();
    _droplets->MarkRenderStateDirty();
    if (IsValid(_sheets))
    {
        for (int32 index=0;index<sheetCount;++index)
        {
            _sheets->UpdateInstanceTransform(index,FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector),false,false,true);
        }
        _sheets->MarkRenderStateDirty();
    }
    _effectsVisible = false;
}
void UWaterInteractionComponent::UpdateDroplets(float const deltaSeconds)
{
    for (auto& droplet : _drops)
    {
        droplet._age += deltaSeconds;
    }
}
void UWaterInteractionComponent::UpdateCharacter(float const deltaSeconds)
{
    if (!IsValid(_character))
    {
        return;
    }
    TObjectPtr<UCharacterMovementComponent> const movement = _character->GetCharacterMovement();
    auto const velocity = _character->GetVelocity();
    auto const falling = movement->IsFalling();
    auto const foot = _character->GetActorLocation()-FVector(0,0,_character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    FVector surface;
    FVector normal;
    auto const water = FindSurface(foot,surface,normal);
    auto const depth = water ? surface.Z-foot.Z : -10000;
    auto const contact = water && depth>=-12 && depth<=LegLength()*1.8F;
    _contactDepth = FMath::Max(0.0F,float(depth));
    auto const previousWet = _wet;
    _wet = contact;
    if (!_initializedFoot)
    {
        _lastFoot = foot;
        _initializedFoot = true;
    }
    if (contact)
    {
        _lastWater = surface;
    }
    if (_settings.FindRef(TEXT("WaterCharacter"))>.5F)
    {
        if (!_wasFalling && falling)
        {
            _waterEntryHandled = false;
        }
        if (!_wasFalling && falling && previousWet && velocity.Z>20)
        {
            Emit(_lastWater,3,1);
        }
        if (contact && _wasFalling && velocity.Z<=0 && !_waterEntryHandled && _impactCooldown<=0)
        {
            Emit(surface,4,FMath::Clamp(float(FMath::Max(_previousFallSpeed,-velocity.Z))/500.0F,.4F,2.0F));
            _impactCooldown = .3F;
            _waterEntryHandled = true;
        }
        TObjectPtr<UCharacterDodgeComponent> const dodge = _character->FindComponentByClass<UCharacterDodgeComponent>();
        auto const dodging = IsValid(dodge) && dodge->IsDodging();
        if (contact && dodging && !_wasDodge)
        {
            Emit(surface,5,dodge->IsQuickStepping() ? 1 : 1.4F);
            _dodgeTrailCount = 0;
            _dodgeTrailPosition = surface;
            _dodgeTrailTime = _elapsed;
        }
        if (contact && dodging && _wasDodge && _dodgeTrailCount<3 && _elapsed-_dodgeTrailTime>.08F && FVector::Dist2D(surface,_dodgeTrailPosition)>35)
        {
            Emit(surface,5,.45F);
            ++_dodgeTrailCount;
            _dodgeTrailPosition = surface;
            _dodgeTrailTime = _elapsed;
        }
        _wasDodge = dodging;
        TObjectPtr<UCharacterCombatComponent> const combat = _character->FindComponentByClass<UCharacterCombatComponent>();
        auto const attacking = IsValid(combat) && combat->IsAttacking();
        if (contact && !falling && attacking && _pendingAction && combat->GetAttackSerial()!=_lastActionSerial)
        {
            Emit(surface,6,1);
            _lastActionSerial = combat->GetAttackSerial();
        }
        _wasAttack = attacking;
        // 허리 근처의 이동 물결은 발걸음 알림과 별도로 몸이 물을 미는 거리를 사용한다.
        if (contact && !falling && !attacking && !dodging && _contactDepth>LegLength()*.65F && velocity.Size2D()>30)
        {
            auto const distance = FVector::Dist2D(foot,_lastFoot);
            _stepDistance += distance<100 ? float(distance) : 0;
            if (_stepDistance>45 && _elapsed-_wakeTime>.16F)
            {
                Emit(surface,7,FMath::Clamp(float(velocity.Size2D()/400),.3F,.8F));
                _stepDistance = 0;
                _wakeTime = _elapsed;
            }
        }
    }
    if (!contact || falling)
    {
        _stepDistance = 0;
    }
    _pendingAction = false;
    _wasFalling = falling;
    _previousFallSpeed = FMath::Max(_previousFallSpeed*.95F,float(-velocity.Z));
    if (!falling)
    {
        _previousFallSpeed = 0;
    }
    _lastFoot = foot;
    _impactCooldown = FMath::Max(0.0F,_impactCooldown-deltaSeconds);
}
void UWaterInteractionComponent::Update(float const deltaSeconds, float const rain, float const snow, float const light)
{
    if (!IsReady() || _settings.IsEmpty())
    {
        return;
    }
    if (_instancesDirty)
    {
        _rings->MarkRenderStateDirty();
        _droplets->MarkRenderStateDirty();
        if (IsValid(_sheets))
        {
            _sheets->MarkRenderStateDirty();
        }
        _instancesDirty = false;
    }
    _dropMaterial->SetScalarParameterValue(TEXT("PreviousEffectTime"),_elapsed);
    _elapsed += deltaSeconds;
    _dropMaterial->SetScalarParameterValue(TEXT("EffectTime"),_elapsed);
    _ringMaterial->SetScalarParameterValue(TEXT("EffectTime"),_elapsed);
    if (IsValid(_sheetMaterial))
    {
        _sheetMaterial->SetScalarParameterValue(TEXT("EffectTime"),_elapsed);
        _sheetMaterial->SetScalarParameterValue(TEXT("Light"),FMath::Max(.35F,light));
    }
    _ringMaterial->SetScalarParameterValue(TEXT("Light"),FMath::Max(.35F,light));
    _dropMaterial->SetScalarParameterValue(TEXT("Light"),FMath::Max(.35F,light));
    if (_settings.FindRef(TEXT("WaterEnabled"))<.5F)
    {
        ClearEffects();
        _wet = false;
        _initializedFoot = false;
        return;
    }
    if (!IsValid(_character))
    {
        _character = UGameplayStatics::GetPlayerCharacter(this,0);
        if (IsValid(_character))
        {
            AddTickPrerequisiteComponent(_character->GetMesh());
        }
    }
    UpdateDroplets(deltaSeconds);
    if (!IsValid(_character))
    {
        return;
    }
    _searchTime += deltaSeconds;
    if (_searchTime>=1)
    {
        _searchTime = 0;
        _nearby.Reset();
        for (int32 index=0;index<_data->_triangles.Num();++index)
        {
            auto const& t = _data->_triangles[index];
            if (FVector::DistSquared2D((t._a+t._b+t._c)/3,_character->GetActorLocation())<FMath::Square(1800.0F))
            {
                _nearby.Add(index);
            }
        }
    }
    auto const rainRate = rain*_settings.FindRef(TEXT("WaterRain"));
    auto const snowRate = snow*_settings.FindRef(TEXT("WaterSnow"));
    if (rainRate+snowRate<=.001F)
    {
        _weatherBudget = 0;
        return;
    }
    auto const quality = FMath::RoundToInt(_settings.FindRef(TEXT("WeatherQuality")));
    _weatherBudget = FMath::Min(6.0F,_weatherBudget+deltaSeconds*(rainRate*30+snowRate*12)*(quality==0 ? .4F : quality==1 ? .7F : 1));
    while (_weatherBudget>=1 && !_nearby.IsEmpty())
    {
        _weatherBudget -= 1;
        auto const& t = _data->_triangles[_nearby[_random.RandRange(0,_nearby.Num()-1)]];
        auto u = _random.FRand();
        auto v = _random.FRand();
        if (u+v>1)
        {
            u = 1-u;
            v = 1-v;
        }
        Emit(t._a+(t._b-t._a)*u+(t._c-t._a)*v,rainRate>snowRate ? 0 : 1,.8F);
    }
}
int32 UWaterInteractionComponent::GetActiveDroplets() const
{
    int32 active = 0;
    for (auto const& droplet : _drops)
    {
        active += droplet._age<droplet._lifetime ? 1 : 0;
    }
    return active;
}
bool UWaterInteractionComponent::FindWalkableLocation(FVector& location) const
{
    if (!IsValid(_data))
    {
        return false;
    }
    TArray<int32> candidates;
    for (int32 index=0;index<_data->_triangles.Num();++index)
    {
        candidates.Add(index);
    }
    TObjectPtr<APawn> const player = UGameplayStatics::GetPlayerPawn(this,0);
    auto const origin = IsValid(player) ? player->GetActorLocation() : FVector::ZeroVector;
    candidates.Sort([&](int32 const a,int32 const b)
    {
        auto const& first = _data->_triangles[a];
        auto const& second = _data->_triangles[b];
        return FVector::DistSquared2D((first._a+first._b+first._c)/3,origin)<FVector::DistSquared2D((second._a+second._b+second._c)/3,origin);
    });
    for (int32 const index : candidates)
    {
        auto const& t = _data->_triangles[index];
        auto const surface = (t._a+t._b+t._c)/3;
        FHitResult hit;
        FCollisionQueryParams params(SCENE_QUERY_STAT(WaterWalkable),true);
        if (GetWorld()->LineTraceSingleByChannel(hit,surface+FVector(0,0,120),surface-FVector(0,0,120),ECC_Visibility,params)
            && hit.ImpactNormal.Z>.7 && hit.ImpactPoint.Z<surface.Z-20 && hit.ImpactPoint.Z>surface.Z-110 && Exposed(surface))
        {
            location = hit.ImpactPoint;
            return true;
        }
    }
    return false;
}

