#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WaterInteractionComponent.generated.h"
class UWaterSurfaceData;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class ACharacter;

struct FWaterFootContactSample
{
    FVector _foot;
    FVector _surface;
    float _depth = 0;
    float _legLength = 0;
    float _delay = 0;
    int32 _side = 0;
};

struct FWaterDroplet
{
    FVector _position = FVector::ZeroVector;
    FVector _velocity = FVector::ZeroVector;
    float _age = 10;
    float _lifetime = .6F;
    float _radius = 1;
};

struct FWaterActionSample
{
    int32 _kind = 0;
    float _radius = 0;
    int32 _droplets = 0;
    float _depth = 0;
    FVector _direction = FVector::ForwardVector;
};

// 표면 판정과 재사용 효과를 관리하며 캐릭터 이동·충돌은 변경하지 않는다.
UCLASS()
class ACTIONRPG_API UWaterInteractionComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UWaterInteractionComponent();
    virtual void BeginPlay() override;
    virtual void TickComponent(float const deltaSeconds,ELevelTick const tickType,FActorComponentTickFunction* const tickFunction) override;
    void QueueFootContact(int32 const side);
    void QueueActionContact() { _pendingAction = true; ++_actionNotifyCount; }
    int32 GetActionNotifyCount() const { return _actionNotifyCount; }
    TArray<FWaterActionSample> const& GetActionSamples() const { return _actionSamples; }
    FVector2D DepthResponse(float const normalizedDepth) const;
    int32 GetFootNotifyCount() const { return _footNotifyCount; }
    TArray<FWaterFootContactSample> const& GetFootSamples() const { return _footSamples; }
    void Configure(TMap<FName,float> const& settings) { _settings = settings; }
    void Update(float const deltaSeconds, float const rain, float const snow, float const light);
    bool FindSurface(FVector const& point, FVector& surface, FVector& normal) const;
    bool Emit(FVector const& point, int32 const kind, float const strength = 1);
    bool IsReady() const;
    bool IsWet() const { return _wet; }
    bool Verify();
    bool FindWalkableLocation(FVector& location) const;
    int32 GetEmissionCount(int32 const kind) const { return _counts.IsValidIndex(kind) ? _counts[kind] : 0; }
    int32 GetActiveDroplets() const;
private:
    void BuildGrid();
    void ClearEffects();
    void UpdateCharacter(float const deltaSeconds);
    void ProcessFootContacts();
    FVector FootPosition(int32 const side) const;
    float LegLength() const;
    FVector2D ActionDepthResponse(float const normalizedDepth) const;
    void EmitSheets(FVector const& surface,FVector const& normal,FVector const& direction,int32 const kind,float const radius,float const height,float const power,float const lifetime);
    void UpdateDroplets(float const deltaSeconds);
    bool Exposed(FVector const& surface) const;
    UPROPERTY() TObjectPtr<UWaterSurfaceData> _data;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> _rings;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> _droplets;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> _sheets;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> _ringMaterial;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> _dropMaterial;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> _sheetMaterial;
    UPROPERTY() TObjectPtr<ACharacter> _character;
    TMap<FName,float> _settings;
    TMap<FIntPoint,TArray<int32>> _grid;
    TArray<FWaterDroplet> _drops;
    TArray<int32> _nearby;
    TArray<int32> _counts{0,0,0,0,0,0,0,0};
    FRandomStream _random{6137};
    FVector _lastFoot = FVector::ZeroVector;
    FVector _lastWater = FVector::ZeroVector;
    float _elapsed = 0;
    float _weatherBudget = 0;
    float _searchTime = 1;
    float _stepDistance = 0;
    float _impactCooldown = 0;
    float _previousFallSpeed = 0;
    int32 _ringCursor = 0;
    int32 _dropCursor = 0;
    bool _wet = false;
    bool _wasFalling = false;
    bool _wasDodge = false;
    bool _wasAttack = false;
    bool _initializedFoot = false;
    bool _effectsVisible = false;
    bool _instancesDirty = false;
    TArray<int32> _pendingFeet;
    FVector2D _eventDepthResponse{1,1};
    float _footCooldown[2]{0,0};
    float _contactDepth = 0;
    int32 _footNotifyCount = 0;
    TArray<FWaterFootContactSample> _footSamples;
    float _footNotifyTime[2]{0,0};
    bool _pendingAction = false;
    bool _waterEntryHandled = false;
    int32 _lastActionSerial = -1;
    int32 _actionNotifyCount = 0;
    int32 _sheetCursor = 0;
    int32 _dodgeTrailCount = 0;
    FVector _dodgeTrailPosition = FVector::ZeroVector;
    float _dodgeTrailTime = 0;
    float _wakeTime = 0;
    TArray<FWaterActionSample> _actionSamples;
};
