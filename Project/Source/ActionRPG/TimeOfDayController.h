#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimeOfDayController.generated.h"

class UWeatherPresentationComponent;
class ADirectionalLight;
class ASkyLight;
class AExponentialHeightFog;
class APostProcessVolume;
class UTimeOfDayProfile;
class UWorldTimeSubsystem;
class UMaterialInstanceDynamic;
class ULightComponent;
class UMeshComponent;

USTRUCT()
struct FTODLightBinding
{
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<ULightComponent> _light;
	float _intensity = 0;
};

UCLASS(BlueprintType)
class ACTIONRPG_API ATimeOfDayController : public AActor
{
	GENERATED_BODY()
public:
	ATimeOfDayController();
	virtual void BeginPlay() override;
	virtual void Tick(float const deltaSeconds) override;
	UPROPERTY(EditAnywhere, Category="TOD") TObjectPtr<UTimeOfDayProfile> _profile;
	UPROPERTY(EditInstanceOnly, Category="TOD") TSoftObjectPtr<ADirectionalLight> _sun;
	UPROPERTY(EditInstanceOnly, Category="TOD") TSoftObjectPtr<ASkyLight> _skyLight;
	UPROPERTY(EditInstanceOnly, Category="TOD") TSoftObjectPtr<AExponentialHeightFog> _fog;
	UPROPERTY(EditInstanceOnly, Category="TOD") TSoftObjectPtr<AActor> _skySphere;
	UPROPERTY(EditInstanceOnly, Category="TOD") TSoftObjectPtr<APostProcessVolume> _postProcess;
	// 명시적으로 연결한 생활 조명만 제어한다.
	UPROPERTY(EditInstanceOnly, Category="TOD") TArray<TSoftObjectPtr<AActor>> _nightLights;
	UPROPERTY(EditInstanceOnly, Category="TOD") TArray<TSoftObjectPtr<UMeshComponent>> _nightWindows;
	UPROPERTY(EditInstanceOnly, Category="TOD") TArray<TSoftObjectPtr<UMeshComponent>> _houseWindows;
	UPROPERTY(EditAnywhere, Category="TOD", meta=(ClampMin="0.5", ClampMax="5")) float _windowLightsOffHour = 1;
	UPROPERTY(EditAnywhere, Category="TOD", meta=(ClampMin="1", ClampMax="60")) float _windowFadeMinutes = 30;
	TMap<FName, float> const& GetSettings() const { return _active; }
	TMap<FName, float> const& GetDefaults() const { return _defaults; }
	bool ApplySettings(TMap<FName, float> const& values, FString& error);
	void ApplyEnvironment();
	void RequestSkyRefresh() { _captureDirty = true; }
	float GetDaylight() const;
	float GetLampWeight() const;
	float GetWindowWeight() const;
	FString GetDiagnostics() const;
	TObjectPtr<UWorldTimeSubsystem> GetClock() const;
	bool SavePreset(FString const& path, TMap<FName, float> const& values, FString& error) const;
	bool LoadPreset(FString const& path, TMap<FName, float>& values, FString& error) const;
public:
	UPROPERTY(VisibleAnywhere) TObjectPtr<UWeatherPresentationComponent> _weather;
private:
	UPROPERTY() TObjectPtr<ADirectionalLight> _moon;
	UPROPERTY() TObjectPtr<APostProcessVolume> _environmentPostProcess;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> _presentationDynamic;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> _skyMaterials;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> _waterMaterials;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> _windowMaterials;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> _houseWindowMaterials;
	UPROPERTY() TArray<FTODLightBinding> _lampBindings;
	TMap<FName, float> _active;
	TMap<FName, float> _defaults;
	FLinearColor _sunColor;
	FLinearColor _skyColor;
	FLinearColor _fogColor;
	FLinearColor _zenithColor;
	FLinearColor _horizonColor;
	float _sunIntensity = 3;
	float _skyIntensity = 3;
	float _fogDensity = 0;
	float _baseExposure = 1;
	FRotator _sunRotation;
	float _environmentElapsed = 0;
	float _captureElapsed = 0;
    float _capturedWeatherCloud = 0;
	double _capturedHour = -100;
	bool _captureDirty = true;
	bool _ready = false;
};
