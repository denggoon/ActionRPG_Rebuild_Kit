#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CameraAutomaticDistance.h"
#include "CameraOcclusionComponent.generated.h"

enum class ECameraOcclusionDisplay : uint8
{
    Off,
    Fade,
    Dither,
    Cutout,
    Silhouette
};

class UMeshComponent;
class ACameraOcclusionZone;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UTreeSilhouetteProfile;
struct FMinimalViewInfo;

USTRUCT()
struct FCameraOcclusionBinding
{
	GENERATED_BODY()
	UPROPERTY() TWeakObjectPtr<UMeshComponent> _mesh;
	TArray<float> _originalData;
	float _amount = 0;
	double _lastSeen = 0;
	bool _zone = false;
    TMap<int32, float> _instances;
};

USTRUCT()
struct FCameraSilhouetteBinding
{
	GENERATED_BODY()
	UPROPERTY() TWeakObjectPtr<UMeshComponent> _mesh;
	bool _customDepth = false;
	int32 _stencil = 0;
};

// 렌더링 상태만 변경하고 이동 충돌과 원본 재질 연결은 유지한다.
UCLASS(ClassGroup = (Camera), meta = (BlueprintSpawnableComponent))
class ACTIONRPG_API UCameraOcclusionComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UCameraOcclusionComponent();
	FVector ResolveCamera(FVector const& focus, FVector const& desired, float const deltaSeconds,
		bool const collision, bool const manual, float const approachSpeed, float const restoreSpeed,
		float const verticalFov, float const aspectRatio);
	void ResetCameraState();
	void NotifyManualControl();
	void UpdateVisibility(FVector const& camera, FVector const& focus, float const deltaSeconds,
        FVector const& orthographicForward = FVector::ZeroVector);
	void ApplyPostProcess(FMinimalViewInfo& view);
	void Restore();
    void ApplyDisplay(float const value);
    float GetDisplay() const;
    static float DecodeLegacyDisplay(float const fade, float const mode, float const silhouette);
	FString GetReadout() const;
	int32 GetTraceQueryCount() const { return _traceQueryCount; }
    double GetAutomaticPullFraction() const { return _automaticDistance.GetAmount(); }
    int32 GetCollisionEmergencyCount() const { return _collisionEmergencyCount; }
    int32 GetPredictionQueryCount() const { return _predictionQueryCount; }
	float GetSilhouetteAmount() const { return _silhouetteAmount; }
	int32 GetSilhouetteQueryCount() const { return _silhouetteQueryCount; }
    int32 GetTreeSilhouetteCount() const { return _treeShapes.Num(); }
	bool SupportsFade(TObjectPtr<UMeshComponent> const mesh) const;
	UPROPERTY(EditAnywhere, Category = "가림 대응") float _fadeEnabled = 0;
	UPROPERTY(EditAnywhere, Category = "가림 대응") float _fadeMode = 0;
	UPROPERTY(EditAnywhere, Category = "가림 대응") float _minimumOpacity = 0.2F;
	UPROPERTY(EditAnywhere, Category = "가림 대응") float _fadeDuration = 0.25F;
	UPROPERTY(EditAnywhere, Category = "가림 대응") float _clearDelay = 0.15F;
	UPROPERTY(EditAnywhere, Category = "가림 대응") float _cutoutRadius = 90;
	UPROPERTY(EditAnywhere, Category = "가림 대응") float _zoneEnabled = 0;
	UPROPERTY(EditAnywhere, Category = "가림 대응") float _silhouetteEnabled = 1;
	UPROPERTY(EditAnywhere, Category = "가림 대응") float _silhouetteStrength = 0.65F;
	UPROPERTY(EditAnywhere, Category = "가림 대응") float _avoidEnabled = 0;
	UPROPERTY(EditAnywhere, Category = "가림 대응") float _avoidAngle = 35;
	UPROPERTY(EditAnywhere, Category = "가림 대응") float _avoidDelay = 0.4F;
	UPROPERTY(EditAnywhere, Category = "가림 대응") float _avoidSpeed = 40;
	UPROPERTY(EditAnywhere, Category = "가림 대응") float _probeRadius = 20;
	UPROPERTY(EditAnywhere, Category = "시야 확보") float _collisionPolicy = 0;
	UPROPERTY(EditAnywhere, Category = "시야 확보") float _minimumDistance = 220;
	UPROPERTY(EditAnywhere, Category = "시야 확보") float _safetyRadius = 12;
	UPROPERTY(EditAnywhere, Category = "시야 확보") float _approachMargin = 12;
	UPROPERTY(EditAnywhere, Category = "시야 확보") float _fadeTrigger = 0;
	UPROPERTY(EditAnywhere, Category = "시야 확보") float _highViewEnabled = 1;
	UPROPERTY(EditAnywhere, Category = "시야 확보") float _highViewAngle = 75;
	UPROPERTY(EditAnywhere, Category = "시야 확보") float _highViewHeight = 200;
	UPROPERTY(EditAnywhere, Category = "시야 확보") float _highViewDelay = 0.35F;
	UPROPERTY(EditAnywhere, Category = "시야 확보") float _minimumHold = 0.8F;
	UPROPERTY(EditAnywhere, Category = "시야 확보") float _returnTime = 1.2F;
	UPROPERTY(EditAnywhere, Category = "시야 확보") float _transitionTime = 0.35F;
protected:
	virtual void EndPlay(EEndPlayReason::Type const reason) override;
private:
    struct FTreeShape
    {
        TWeakObjectPtr<UMeshComponent> _mesh;
        FBox _local;
        FBox _world;
        FTransform _transform;
        int32 _instance = INDEX_NONE;
    };
    UPROPERTY() TObjectPtr<UTreeSilhouetteProfile> _treeProfile;
    TArray<FTreeShape> _treeShapes;
    double _treeRefreshAt = -1;
    bool _treeProfileAttempted = false;
    void RefreshTreeShapes();
    FVector _orthographicForward = FVector::ZeroVector;
    FVector GetVisibilityRayStart(FVector const& camera, FVector const& point) const;
    TMap<TWeakObjectPtr<UMeshComponent>, TSet<int32>> FindTreeFadeTargets(FVector const& camera) const;
    bool HitsTreeCrown(FTreeShape const& shape, FVector const& camera) const;
    void RestoreBinding(FCameraOcclusionBinding const& binding);
    TWeakObjectPtr<UMeshComponent> FindTreeOccluder(FVector const& camera) const;
	UPROPERTY() TArray<FCameraOcclusionBinding> _bindings;
	UPROPERTY() TArray<FCameraSilhouetteBinding> _silhouettes;
	UPROPERTY() TObjectPtr<UMaterialInterface> _silhouetteMaterial;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> _silhouetteDynamic;
	float _silhouetteAmount = 0;
	int32 _silhouetteConfirmations = 0;
	TWeakObjectPtr<UMeshComponent> _silhouetteOccluder;
	float _silhouetteClearTime = 0;
	bool _silhouetteTarget = false;
	float _silhouetteQueryElapsed = .1F;
	bool _silhouetteLastBlocked = false;
	int32 _silhouetteQueryCount = 0;
	TWeakObjectPtr<UMeshComponent> FindSilhouetteOccluder(FVector const& camera, FVector const& focus, TArray<TWeakObjectPtr<UMeshComponent>> const& candidates) const;
	double _clock = 0;
	int32 _unsupported = 0;
	int32 _activeZones = 0;
	bool _solverInitialized = false;
    FCameraAutomaticDistance _automaticDistance;
    FVector _previousDesiredCamera=FVector::ZeroVector;
    int32 _collisionEmergencyCount=0;
    int32 _predictionQueryCount=0;
    bool IsCameraTravelFree(FVector const& start,FVector const& end) const;
	bool _atMinimum = false;
	bool _collisionActive = false;
	bool _limitedView = false;
	bool _distanceRecovery = false;
	double _requestedDistance = 0;
	double _minimumPcDistance = 0;
	double _originalCameraHeight = 0;
	float _distanceReturnElapsed = -1;
	double _distanceReturnStart = 0;
	float _offsetReturnElapsed = -1;
	FVector _offsetReturnStart = FVector::ZeroVector;
	float _recoveryElapsed = 0;
	float _recoveryHold = 0;
	float _clearElapsed = 0;
	float _searchElapsed = 0;
	float _manualCooldown = 0;
	FVector _resolvedCamera = FVector::ZeroVector;
	FVector _resolvedFocus = FVector::ZeroVector;
	FVector _recoveryOffset = FVector::ZeroVector;
	FVector _transitionOffset = FVector::ZeroVector;
	FName _recoveryKind;
	FString _collisionDiagnostic;
	TArray<FVector> _visibilityPoints;
	float _viewFov = 60;
	float _viewAspect = 1.77778F;
	bool CanFadeNow() const;
	void UpdateVisibilityPoints();
	FVector ProtectCharacter(FVector const& camera, FVector const& focus) const;
	FVector KeepMinimumDistance(FVector const& camera, FVector const& focus) const;
	bool IsCameraPositionFree(FVector const& camera) const;
	float TraceCameraDistance(FVector const& focus, FVector const& camera, float const radius, bool const allowFade) const;
	float EvaluateVisibility(FVector const& focus, FVector const& camera, bool const allowFade) const;
	FVector FindRecovery(FVector const& focus, FVector const& desired, float const minimum, bool const allowFade);
	TArray<TWeakObjectPtr<UMeshComponent>> FindBlockers(FVector const& camera, FVector const& focus) const;
	struct FTraceResult
	{
		FVector _focus;
		FVector _camera;
		float _radius;
		bool _allowFade;
		float _fraction;
	};
	mutable TArray<FTraceResult> _traceResults;
	mutable uint64 _queryFrame = MAX_uint64;
	mutable TMap<TWeakObjectPtr<UMeshComponent>, bool> _supportFrameCache;
	mutable int32 _traceQueryCount = 0;
	TArray<TWeakObjectPtr<ACameraOcclusionZone>> _zones;
	void BeginQueryFrame() const;
	void RefreshZones();
	void UpdateSilhouette();
};
