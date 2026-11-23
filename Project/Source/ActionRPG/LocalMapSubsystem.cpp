#include "LocalMapSubsystem.h"
#include "LocalMapData.h"
#include "AmbientNpcActor.h"
#include "TrainingDummyActor.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

#include "Misc/ConfigCacheIni.h"

void ULocalMapSubsystem::Initialize(FSubsystemCollectionBase& collection)
{
    Super::Initialize(collection);
    GConfig->GetBool(TEXT("LocalMap"),TEXT("HeadingUp"),_headingUp,GGameUserSettingsIni);
}
void ULocalMapSubsystem::SetHeadingUp(bool const enabled,bool const persist)
{
    _headingUp=enabled;
    if (persist)
    {
        GConfig->SetBool(TEXT("LocalMap"),TEXT("HeadingUp"),enabled,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
}
void ULocalMapSubsystem::Refresh()
{
    TObjectPtr<UWorld> const world = GetWorld();
    if (!IsValid(world))
    {
        return;
    }
    if (_mapWorld.Get()!=world)
    {
        _mapWorld=world;
        _hasWaypoint=false;
        _markers.Reset();
        _nextRefresh=0;
        auto level=world->GetMapName();
        level.RemoveFromStart(world->StreamingLevelsPrefix);
        auto const path=TEXT("/Game/UI/Maps/DA_")+level+TEXT(".DA_")+level;
        _data=LoadObject<ULocalMapData>(nullptr,*path);
    }
    if (world->GetTimeSeconds()<_nextRefresh)
    {
        return;
    }
    _nextRefresh=world->GetTimeSeconds()+.5;
    _markers.Reset();
    for (TActorIterator<AAmbientNpcActor> actor(world);actor;++actor)
    {
        _markers.Add({actor->GetActorLocation(),TEXT("주민"),false});
    }
    for (TActorIterator<ATrainingDummyActor> actor(world);actor;++actor)
    {
        _markers.Add({actor->GetActorLocation(),TEXT("훈련용 허수아비"),true});
    }
}
float ULocalMapSubsystem::DistanceToWaypoint() const
{
    TObjectPtr<APawn> const pawn=UGameplayStatics::GetPlayerPawn(this,0);
    return IsValid(pawn) && _hasWaypoint ? float(FVector::Dist2D(pawn->GetActorLocation(),_waypoint)/100) : 0;
}
