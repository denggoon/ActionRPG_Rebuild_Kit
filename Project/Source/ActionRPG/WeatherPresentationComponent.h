#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WeatherPresentationComponent.generated.h"
class UWaterInteractionComponent;
class UAudioComponent;
class USoundWaveProcedural;
class UNiagaraComponent;
class UNiagaraSystem;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UTextureRenderTarget2D;
class USceneCaptureComponent2D;
class APostProcessVolume;

// 날씨 표현만 담당하며 시간이나 전투 규칙은 변경하지 않는다.
UCLASS()
class ACTIONRPG_API UWeatherPresentationComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UWeatherPresentationComponent();
    virtual void BeginPlay() override;
    void Update(float const deltaSeconds);
    void Configure(TMap<FName, float> const& settings);
    float GetCloudWeight() const { return _cloud; }
    float GetRainWeight() const { return _rain; }
    float GetSnowWeight() const { return _snow; }
    float GetWetness() const { return _wetness; }
    float GetSnowCover() const { return _cover; }
    bool IsReady() const;
    TObjectPtr<UWaterInteractionComponent> GetWaterInteraction() const { return _water; }
    int32 GetActiveParticleCount() const;
    void SetLightWeight(float const value) { _lightWeight = value; }
    bool VerifyRoofDepth();
    bool VerifyFieldMotion();
    bool VerifyRainDirection();
    void SpawnVerificationRoof();
    FString GetDiagnostics() const;
private:
    UPROPERTY() TObjectPtr<UWaterInteractionComponent> _water;
    UPROPERTY() TSoftObjectPtr<UNiagaraSystem> _rainSystem;
    UPROPERTY() TSoftObjectPtr<UNiagaraSystem> _snowSystem;
    UPROPERTY() TSoftObjectPtr<UMaterialInterface> _particleMaterial;
    UPROPERTY() TSoftObjectPtr<UMaterialInterface> _surfaceMaterial;
    UPROPERTY() TObjectPtr<UNiagaraComponent> _rainEffect;
    UPROPERTY() TObjectPtr<UNiagaraComponent> _snowEffect;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> _rainMaterial;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> _snowMaterial;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> _surfaceDynamic;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> _roofTexture;
    UPROPERTY() TObjectPtr<USceneCaptureComponent2D> _roofCapture;
    UPROPERTY() TObjectPtr<APostProcessVolume> _surfaceVolume;
    UPROPERTY() TObjectPtr<UAudioComponent> _audio;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> _sound;
    UPROPERTY() TObjectPtr<AActor> _verificationRoof;
    FRandomStream _noise{7919};
    float _soundFilter = 0;
    float _lightWeight = 1;
    float _shelterAudio = 1;
    TMap<FName, float> _settings;
    FVector _captureCenter = FVector::ZeroVector;
    FVector _fieldOrigin = FVector::ZeroVector;
    FVector2D _windDisplacement = FVector2D::ZeroVector;
    FVector _rainVelocity = FVector(0,0,-1800);
    FVector _fieldViewRight = FVector::RightVector;
    FVector _fieldViewUp = FVector::UpVector;
    double _fieldSeconds = 0;
    int32 _fieldQuality = -1;
    float _rain = 0;
    float _snow = 0;
    float _cloud = 0;
    float _wetness = 0;
    float _cover = 0;
    float _captureElapsed = 1;
    int32 _quality = -1;
};
