#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CameraOcclusionZone.generated.h"

class UBoxComponent;
class UMeshComponent;

// 플레이어가 구역 안에 있을 때 지정된 지붕·벽만 숨긴다.
UCLASS()
class ACTIONRPG_API ACameraOcclusionZone : public AActor
{
	GENERATED_BODY()
public:
	ACameraOcclusionZone();
	static TArray<TWeakObjectPtr<ACameraOcclusionZone>> GetActiveZones(TObjectPtr<UWorld> const world);
	bool Contains(FVector const& location) const;
	TArray<TWeakObjectPtr<UMeshComponent>> const& GetMembers() const;
	UPROPERTY(VisibleAnywhere, Category = "가림 구역") TObjectPtr<UBoxComponent> _bounds;
	UPROPERTY(EditAnywhere, Category = "가림 구역") TArray<TSoftObjectPtr<AActor>> _members;
	UPROPERTY(EditAnywhere, Category = "가림 구역") FName _memberTag;
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type const reason) override;
private:
	mutable double _memberRefresh = -1;
	mutable TArray<TWeakObjectPtr<UMeshComponent>> _cachedMembers;
};
