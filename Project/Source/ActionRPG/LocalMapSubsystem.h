#pragma once
#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "LocalMapSubsystem.generated.h"
class ULocalMapData;

struct FLocalMapMarker
{
    FVector _location;
    FString _name;
    bool _training = false;
};

UCLASS()
class ACTIONRPG_API ULocalMapSubsystem : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& collection) override;
    void Refresh();
    bool IsHeadingUp() const { return _headingUp; }
    void SetHeadingUp(bool const enabled,bool const persist=true);
    TObjectPtr<ULocalMapData> GetData() const { return _data; }
    TArray<FLocalMapMarker> const& GetMarkers() const { return _markers; }
    void SetWaypoint(FVector const& location) { _waypoint=location; _hasWaypoint=true; }
    void ClearWaypoint() { _hasWaypoint=false; }
    bool HasWaypoint() const { return _hasWaypoint; }
    FVector GetWaypoint() const { return _waypoint; }
    float DistanceToWaypoint() const;
private:
    UPROPERTY() TObjectPtr<ULocalMapData> _data;
    TWeakObjectPtr<UWorld> _mapWorld;
    TArray<FLocalMapMarker> _markers;
    FVector _waypoint;
    double _nextRefresh = 0;
    bool _hasWaypoint = false;
    bool _headingUp = false;
};
