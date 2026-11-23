#include "WeatherPresentationComponent.h"
#include "WaterInteractionComponent.h"
#include "NiagaraComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Components/AudioComponent.h"
#include "NiagaraSystem.h"
#include "NiagaraSystemInstanceController.h"
#include "NiagaraSystemInstance.h"
#include "NiagaraEmitterInstance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/ConstructorHelpers.h"
#include "TimeOfDayProfile.h"

UWeatherPresentationComponent::UWeatherPresentationComponent()
{
    _rainSystem = TSoftObjectPtr<UNiagaraSystem>(FSoftObjectPath(TEXT("/Game/Environment/Weather/NS_Rain.NS_Rain")));
    _snowSystem = TSoftObjectPtr<UNiagaraSystem>(FSoftObjectPath(TEXT("/Game/Environment/Weather/NS_Snow.NS_Snow")));
    _particleMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Environment/Weather/M_Precipitation.M_Precipitation")));
    _surfaceMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Environment/Weather/M_WeatherSurface.M_WeatherSurface")));
}

void UWeatherPresentationComponent::BeginPlay()
{
    Super::BeginPlay();
    if (GetNetMode() == NM_DedicatedServer)
    {
        SetComponentTickEnabled(false);
        return;
    }
    _rainSystem.LoadSynchronous();
    _snowSystem.LoadSynchronous();
    _particleMaterial.LoadSynchronous();
    _surfaceMaterial.LoadSynchronous();
    _settings = GetTODDefaults();
    _water = NewObject<UWaterInteractionComponent>(GetOwner());
    GetOwner()->AddInstanceComponent(_water);
    _water->RegisterComponent();
    _water->Configure(_settings);
    _roofTexture = NewObject<UTextureRenderTarget2D>(this);
    _roofTexture->RenderTargetFormat = RTF_RGBA32f;
    _roofTexture->ClearColor = FLinearColor(100000, 0, 0, 0);
    _roofTexture->InitAutoFormat(256, 256);
    _roofCapture = NewObject<USceneCaptureComponent2D>(GetOwner());
    _roofCapture->ProjectionType = ECameraProjectionMode::Orthographic;
    _roofCapture->OrthoWidth = 4800;
    _roofCapture->bAutoCalculateOrthoPlanes = false;
    _roofCapture->bUpdateOrthoPlanes = false;
    _roofCapture->CaptureSource = ESceneCaptureSource::SCS_SceneDepth;
    _roofCapture->TextureTarget = _roofTexture;
    _roofCapture->bCaptureEveryFrame = false;
    _roofCapture->bCaptureOnMovement = false;
    _roofCapture->bAlwaysPersistRenderingState = false;
    _roofCapture->ShowFlags.SetDynamicShadows(false);
    _roofCapture->ShowFlags.SetAtmosphere(false);
    _roofCapture->ShowFlags.SetFog(false);
    _roofCapture->ShowFlags.SetTranslucency(false);
    _roofCapture->ShowFlags.SetParticles(false);
    _roofCapture->RegisterComponent();
    for (bool const snow : {false, true})
    {
        TObjectPtr<UNiagaraComponent> const effect = NewObject<UNiagaraComponent>(GetOwner());
        effect->SetAutoActivate(false);
        effect->SetAsset(snow ? _snowSystem.Get() : _rainSystem.Get());
        effect->SetCastShadow(false);
        effect->SetRenderCustomDepth(false);
        effect->RegisterComponent();
        TObjectPtr<UMaterialInstanceDynamic> const material = UMaterialInstanceDynamic::Create(_particleMaterial.Get(), this);
        if (IsValid(material))
        {
            material->SetTextureParameterValue(TEXT("RoofDepth"), _roofTexture);
            material->SetScalarParameterValue(TEXT("Snow"), snow ? 1 : 0);
            effect->SetVariableMaterial(TEXT("User.WeatherMaterial"), material);
        }
        if (snow)
        {
            _snowEffect = effect;
            _snowMaterial = material;
        }
        else
        {
            _rainEffect = effect;
            _rainMaterial = material;
        }
    }
    _sound = NewObject<USoundWaveProcedural>(this);
    _sound->SetSampleRate(24000);
    _sound->NumChannels = 1;
    _sound->Duration = INDEFINITELY_LOOPING_DURATION;
    _sound->bLooping = false;
    _audio = NewObject<UAudioComponent>(GetOwner());
    _audio->SetAutoActivate(false);
    _audio->SetSound(_sound);
    _audio->bAllowSpatialization = false;
    _audio->RegisterComponent();
    _surfaceVolume = GetWorld()->SpawnActor<APostProcessVolume>();
    _surfaceVolume->SetOwner(GetOwner());
    _surfaceVolume->bUnbound = true;
    _surfaceVolume->Priority = 110;
    _surfaceVolume->BlendWeight = 0;
    if (_surfaceMaterial.IsValid())
    {
        _surfaceDynamic = UMaterialInstanceDynamic::Create(_surfaceMaterial.Get(), this);
        _surfaceDynamic->SetTextureParameterValue(TEXT("RoofDepth"), _roofTexture);
        _surfaceVolume->AddOrUpdateBlendable(_surfaceDynamic, 1);
    }
}

void UWeatherPresentationComponent::Configure(TMap<FName, float> const& settings)
{
    _settings = settings;
    if (IsValid(_water))
    {
        _water->Configure(settings);
    }
}

bool UWeatherPresentationComponent::IsReady() const
{
    return _rainSystem.IsValid() && _snowSystem.IsValid() && _particleMaterial.IsValid() && IsValid(_surfaceDynamic);
}

void UWeatherPresentationComponent::Update(float const deltaSeconds)
{
    if (_settings.IsEmpty() || !IsReady())
    {
        return;
    }
    auto const mode = FMath::RoundToInt(_settings.FindRef(TEXT("WeatherMode")));
    auto const intensity = _settings.FindRef(TEXT("WeatherIntensity"));
    auto const duration = FMath::Max(.1F, _settings.FindRef(TEXT("WeatherTransition")));
    auto const step = FMath::Min(deltaSeconds, .25F) / duration;
    _rain = FMath::FInterpConstantTo(_rain, mode == 1 ? intensity : 0, 1, step);
    _snow = FMath::FInterpConstantTo(_snow, mode == 2 ? intensity : 0, 1, step);
    _cloud = FMath::FInterpConstantTo(_cloud, mode == 0 ? 0 : _settings.FindRef(TEXT("WeatherClouds")), 1, step);
    auto const wetTarget = _rain * _settings.FindRef(TEXT("WeatherWetness"));
    auto const coverTarget = _snow * _settings.FindRef(TEXT("WeatherSnowCover"));
    _wetness = FMath::FInterpConstantTo(_wetness, wetTarget, deltaSeconds, wetTarget > _wetness ? .1F : .015F);
    _cover = FMath::FInterpConstantTo(_cover, coverTarget, deltaSeconds, coverTarget > _cover ? .04F : .01F);
    if (_settings.FindRef(TEXT("WeatherWetness")) <= 0)
    {
        _wetness = 0;
    }
    if (_settings.FindRef(TEXT("WeatherSnowCover")) <= 0)
    {
        _cover = 0;
    }
    if (IsValid(_water))
    {
        _water->Update(deltaSeconds,_rain,_snow,_lightWeight);
    }
    auto const visible = _rain > .001F || _snow > .001F || _wetness > .001F || _cover > .001F;
    if (!visible)
    {
        if (_rainEffect->IsActive())
        {
            _rainEffect->DeactivateImmediate();
        }
        if (_snowEffect->IsActive())
        {
            _snowEffect->DeactivateImmediate();
        }
        _surfaceVolume->BlendWeight = 0;
        if (_audio->IsPlaying())
        {
            _audio->Stop();
            _sound->ResetAudio();
        }
        return;
    }
    TObjectPtr<APlayerCameraManager> const camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
    if (!IsValid(camera))
    {
        return;
    }
    auto const center = camera->GetCameraLocation() + camera->GetCameraRotation().Vector() * 450;
    auto const quality = FMath::RoundToInt(_settings.FindRef(TEXT("WeatherQuality")));
    if (quality != _quality)
    {
        _quality = quality;
        auto const resolution = quality >= 2 ? 512 : 256;
        _roofTexture->ResizeTarget(resolution, resolution);
        _captureElapsed = 1;
    }
    _captureElapsed += deltaSeconds;
    if (visible && (_captureElapsed > (quality == 0 ? .5F : .25F) || FVector::DistSquared(center, _captureCenter) > FMath::Square(400.0)))
    {
        _captureCenter = center;
        _roofCapture->SetWorldLocation(FVector(center.X, center.Y, center.Z + 8000));
        _roofCapture->SetWorldRotation(FRotator(-90, 0, 0));
        _roofCapture->CaptureScene();
        FHitResult hit;
        FCollisionQueryParams query(SCENE_QUERY_STAT(WeatherShelter), true);
        query.AddIgnoredActor(GetOwner());
        query.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this, 0));
        auto const blocked = GetWorld()->LineTraceSingleByChannel(hit, camera->GetCameraLocation(), camera->GetCameraLocation() + FVector(0,0,8000), ECC_Visibility, query);
        _shelterAudio = blocked ? .25F : 1.0F;
        _captureElapsed = 0;
    }
    auto const angle = FMath::DegreesToRadians(_settings.FindRef(TEXT("WeatherWindDirection")));
    auto const wind = FVector(FMath::Cos(angle), FMath::Sin(angle), 0) * _settings.FindRef(TEXT("WeatherWindSpeed"));
    auto const roof = FLinearColor(_captureCenter.X, _captureCenter.Y, _captureCenter.Z + 8000, 4800);
    auto const oldOrigin = _fieldOrigin;
    auto const oldWind = _windDisplacement;
    auto const oldSeconds = _fieldSeconds;
    auto const oldVelocity = _rainVelocity;
    auto const oldRight = _fieldViewRight;
    auto const oldUp = _fieldViewUp;
    _rainVelocity = wind + FVector(0,0,-1800);
    _fieldViewRight = camera->GetCameraRotation().RotateVector(FVector::RightVector);
    _fieldViewUp = camera->GetCameraRotation().RotateVector(FVector::UpVector);
    auto const hadActiveField = _rainEffect->IsActive() || _snowEffect->IsActive();
    _fieldOrigin = FVector(center.X,center.Y,center.Z+300);
    _fieldSeconds = FMath::Fmod(_fieldSeconds + deltaSeconds, 300.0);
    _windDisplacement.X = FMath::Fmod(_windDisplacement.X + wind.X * deltaSeconds, 2800.0);
    _windDisplacement.Y = FMath::Fmod(_windDisplacement.Y + wind.Y * deltaSeconds, 2800.0);
    auto const qualityChanged = _fieldQuality != quality;
    _fieldQuality = quality;
    for (bool const snow : {false, true})
    {
        auto const effect = snow ? _snowEffect : _rainEffect;
        auto const material = snow ? _snowMaterial : _rainMaterial;
        auto const weight = snow ? _snow : _rain;
        effect->SetWorldLocation(_fieldOrigin);
        auto const count = FMath::RoundToInt((snow ? 3840 : 6300) * (quality == 0 ? .35F : quality == 1 ? .65F : 1.0F));
        effect->SetVariableInt(TEXT("User.Count"), count);
        material->SetVectorParameterValue(TEXT("FieldOrigin"), FLinearColor(_fieldOrigin));
        material->SetVectorParameterValue(TEXT("WindOffset"), FLinearColor(_windDisplacement.X,_windDisplacement.Y,0,0));
        material->SetScalarParameterValue(TEXT("FieldSeconds"), static_cast<float>(_fieldSeconds));
        material->SetVectorParameterValue(TEXT("PreviousFieldOrigin"), FLinearColor(hadActiveField && !qualityChanged ? oldOrigin : _fieldOrigin));
        auto const previousWind = hadActiveField && !qualityChanged ? oldWind : _windDisplacement;
        material->SetVectorParameterValue(TEXT("PreviousWindOffset"), FLinearColor(previousWind.X,previousWind.Y,0,0));
        material->SetScalarParameterValue(TEXT("PreviousFieldSeconds"), static_cast<float>(hadActiveField && !qualityChanged ? oldSeconds : _fieldSeconds));
        material->SetVectorParameterValue(TEXT("RainVelocity"),FLinearColor(_rainVelocity));
        material->SetVectorParameterValue(TEXT("ViewRight"),FLinearColor(_fieldViewRight));
        material->SetVectorParameterValue(TEXT("ViewUp"),FLinearColor(_fieldViewUp));
        material->SetVectorParameterValue(TEXT("PreviousRainVelocity"),FLinearColor(hadActiveField && !qualityChanged ? oldVelocity : _rainVelocity));
        material->SetVectorParameterValue(TEXT("PreviousViewRight"),FLinearColor(hadActiveField && !qualityChanged ? oldRight : _fieldViewRight));
        material->SetVectorParameterValue(TEXT("PreviousViewUp"),FLinearColor(hadActiveField && !qualityChanged ? oldUp : _fieldViewUp));
        material->SetScalarParameterValue(TEXT("ParticleSize"), _settings.FindRef(snow ? TEXT("WeatherSnowSize") : TEXT("WeatherRainLength")));
        material->SetVectorParameterValue(TEXT("ParticleColor"), (snow ? FLinearColor(.85F,.9F,1) : FLinearColor(.65F,.76F,.88F)) * _lightWeight);
        material->SetScalarParameterValue(TEXT("Strength"), weight);
        material->SetScalarParameterValue(TEXT("Shelter"), _settings.FindRef(TEXT("WeatherShelter")));
        material->SetVectorParameterValue(TEXT("RoofInfo"), roof);
        if (weight > .001F)
        {
            if (qualityChanged && effect->IsActive())
            {
                effect->ReinitializeSystem();
            }
            else if (!effect->IsActive())
            {
                effect->Activate(true);
            }
        }
        else if (effect->IsActive())
        {
            effect->DeactivateImmediate();
        }
    }
    auto const soundVolume = _rain * _settings.FindRef(TEXT("WeatherSound")) * _shelterAudio * .28F;
    _audio->SetVolumeMultiplier(soundVolume);
    if (soundVolume > .001F)
    {
        if (_sound->GetAvailableAudioByteCount() < 4800)
        {
            TArray<int16> samples;
            samples.SetNumUninitialized(4800);
            for (auto& sample : samples)
            {
                auto const white = _noise.FRandRange(-1.0F, 1.0F);
                _soundFilter = _soundFilter * .87F + white * .13F;
                sample = static_cast<int16>((white * .25F + _soundFilter * .75F) * 20000);
            }
            _sound->QueueAudio(reinterpret_cast<uint8 const*>(samples.GetData()), samples.Num() * sizeof(int16));
        }
        if (!_audio->IsPlaying())
        {
            _audio->Play();
        }
    }
    else if (_audio->IsPlaying())
    {
        _audio->Stop();
        _sound->ResetAudio();
    }
    _surfaceDynamic->SetVectorParameterValue(TEXT("RoofInfo"), roof);
    _surfaceDynamic->SetScalarParameterValue(TEXT("Wetness"), _wetness);
    _surfaceDynamic->SetScalarParameterValue(TEXT("SnowCover"), _cover);
    _surfaceDynamic->SetScalarParameterValue(TEXT("Ripples"), _rain * _settings.FindRef(TEXT("WeatherRipples")));
    _surfaceVolume->BlendWeight = visible ? 1 : 0;
}

int32 UWeatherPresentationComponent::GetActiveParticleCount() const
{
    int32 count = 0;
    for (auto const& effect : {_rainEffect, _snowEffect})
    {
        if (IsValid(effect) && effect->IsActive())
        {
            auto const instance = effect->GetSystemInstanceController();
            if (instance.IsValid() && instance->IsValid())
            {
                for (auto const& emitter : instance->GetSystemInstance_Unsafe()->GetEmitters())
                {
                    count += emitter->GetNumParticles();
                }
            }
        }
    }
    return count;
}

FString UWeatherPresentationComponent::GetDiagnostics() const
{
    return FString::Printf(TEXT("날씨 효과 %s · 비 %.0f%% · 눈 %.0f%% · 젖음 %.0f%% · 적설 %.0f%% · 지붕 지도 %d"),
        IsReady() ? TEXT("연결") : TEXT("누락"), _rain * 100, _snow * 100, _wetness * 100, _cover * 100, _quality >= 2 ? 512 : 256);
}

bool UWeatherPresentationComponent::VerifyRoofDepth()
{
#if !UE_BUILD_SHIPPING
    auto const pixel = UKismetRenderingLibrary::ReadRenderTargetRawPixel(this, _roofTexture, _roofTexture->SizeX / 2, _roofTexture->SizeY / 2, false);
    FHitResult hit;
    FCollisionQueryParams query(SCENE_QUERY_STAT(WeatherRoofVerification), true);
    query.AddIgnoredActor(GetOwner());
    auto const start = _roofCapture->GetComponentLocation();
    auto const found = GetWorld()->LineTraceSingleByChannel(hit, start, start-FVector(0,0,16000), ECC_Visibility, query);
    auto const height = start.Z - pixel.R;
    auto const text = FString::Printf(TEXT("지도 깊이 %.2f · 지도 높이 %.2f · 충돌 높이 %.2f · 조회 %d"),pixel.R,height,hit.ImpactPoint.Z,found);
    FFileHelper::SaveStringToFile(text, *(FPaths::ProjectSavedDir() / TEXT("WeatherVerification/roof-depth.txt")));
    return found && FMath::Abs(height-hit.ImpactPoint.Z) < 150;
#else
    return true;
#endif
}

void UWeatherPresentationComponent::SpawnVerificationRoof()
{
#if !UE_BUILD_SHIPPING
    TObjectPtr<AStaticMeshActor> const roof = GetWorld()->SpawnActor<AStaticMeshActor>();
    roof->SetMobility(EComponentMobility::Movable);
    roof->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    roof->SetActorLocation(_captureCenter + FVector(0,0,500));
    roof->SetActorScale3D(FVector(4,4,.2));
    roof->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
    _verificationRoof = roof;
    _captureElapsed = 1;
#endif
}
