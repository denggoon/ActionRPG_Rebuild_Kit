#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TimerManager.h"
#include "CameraOcclusionVerificationComponent.generated.h"

class UCameraSettingsWidget;
class UStaticMeshComponent;

UCLASS()
class ACTIONRPG_API UCameraOcclusionVerificationComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UCameraOcclusionVerificationComponent();
	bool GetTerrainCamera(FVector& location) const;
protected:
	virtual void BeginPlay() override;
private:
	FTimerHandle _timer;
	void Verify();
	void Capture();
	void CaptureTerrain();
	void CaptureRealOcclusion();
    void VerifyTrees();
    TArray<TSharedPtr<FJsonValue>> _treeChecks;
    UPROPERTY() TObjectPtr<AActor> _treeActor;
	TArray<FVector> _terrainPositions;
	TArray<FVector> _terrainCameras;
	TArray<FString> _terrainNames;
	FVector _terrainCamera = FVector::ZeroVector;
	bool _terrainActive = false;
	int32 _captureStep = 0;
	FVector _captureOrigin = FVector::ZeroVector;
	UPROPERTY() TObjectPtr<AActor> _captureWall;
	TWeakObjectPtr<UStaticMeshComponent> _realOcclusionWall;
	UPROPERTY() TObjectPtr<UCameraSettingsWidget> _capturePanel;
};
