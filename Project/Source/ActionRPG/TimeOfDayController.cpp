#include "TimeOfDayController.h"
#include "WeatherPresentationComponent.h"
#include "TimeOfDayProfile.h"
#include "WorldTimeSubsystem.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/MeshComponent.h"
#include "LandscapeProxy.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "EngineUtils.h"

ATimeOfDayController::ATimeOfDayController()
{
	_weather = CreateDefaultSubobject<UWeatherPresentationComponent>(TEXT("WeatherPresentation"));
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
}

TObjectPtr<UWorldTimeSubsystem> ATimeOfDayController::GetClock() const
{
	return IsValid(GetGameInstance()) ? GetGameInstance()->GetSubsystem<UWorldTimeSubsystem>() : nullptr;
}

void ATimeOfDayController::BeginPlay()
{
	Super::BeginPlay();
	// 중복 제어기가 같은 시계를 두 번 진행시키는 것을 방지한다.
	for (TActorIterator<ATimeOfDayController> other(GetWorld()); other; ++other)
	{
		if (other->GetUniqueID() < GetUniqueID())
		{
			SetActorTickEnabled(false);
			UE_LOG(LogTemp, Error, TEXT("TOD 제어기가 중복 배치되어 후속 제어기를 중지했습니다."));
			return;
		}
	}
	if (!IsValid(_profile))
	{
		_profile = NewObject<UTimeOfDayProfile>(this);
	}
	FString error;
	auto profileValues = _profile->_settings;
	auto const validProfile = UpgradeTODSettings(profileValues, error);
	_defaults = validProfile ? profileValues : GetTODDefaults();
	if (!validProfile)
	{
		UE_LOG(LogTemp, Warning, TEXT("TOD 프로파일 오류로 공통 기본값 사용: %s"), *error);
	}
	_active = _defaults;
	_weather->Configure(_active);
	auto const clock = GetClock();
	if (!IsValid(clock) || !_sun.IsValid() || !_skyLight.IsValid() || !_skySphere.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("TOD 필수 환경 참조가 없습니다. 레벨 연결 검사를 실행하세요."));
		SetActorTickEnabled(false);
		return;
	}
	clock->InitializeClock(_active[TEXT("StartHour")], _active[TEXT("DayMinutes")], _active[TEXT("Rate")]);
	clock->Configure(_active[TEXT("DayMinutes")], _active[TEXT("Rate")]);
	TObjectPtr<ULightComponent> const sun = _sun.Get()->GetLightComponent();
	_sunIntensity = sun->Intensity;
	_sunColor = sun->GetLightColor();
	_sunRotation = _sun.Get()->GetActorRotation();
	TObjectPtr<USkyLightComponent> const sky = _skyLight.Get()->GetLightComponent();
	_skyIntensity = sky->Intensity;
	_skyColor = FLinearColor(sky->LightColor);
	if (_fog.IsValid())
	{
		TObjectPtr<UExponentialHeightFogComponent> const fog = _fog.Get()->GetComponent();
		_fogDensity = fog->FogDensity;
		_fogColor = fog->FogInscatteringLuminance;
	}
	if (_postProcess.IsValid())
	{
		_baseExposure = _postProcess.Get()->Settings.AutoExposureBias;
	}
	_moon = GetWorld()->SpawnActor<ADirectionalLight>();
	_moon->SetOwner(this);
	_moon->GetLightComponent()->SetMobility(EComponentMobility::Movable);
	_moon->GetLightComponent()->SetLightColor(FLinearColor(0.38F, 0.52F, 1));
	_environmentPostProcess = GetWorld()->SpawnActor<APostProcessVolume>();
	_environmentPostProcess->SetOwner(this);
	_environmentPostProcess->bUnbound = true;
	_environmentPostProcess->Priority = 100;
	if (IsValid(_profile->_presentationMaterial))
	{
		_presentationDynamic = UMaterialInstanceDynamic::Create(_profile->_presentationMaterial, this);
		_environmentPostProcess->AddOrUpdateBlendable(_presentationDynamic, 1);
	}
	TArray<TObjectPtr<UMeshComponent>> meshes;
	_skySphere.Get()->GetComponents(meshes);
	for (auto const& mesh : meshes)
	{
		for (int32 slot = 0; slot < mesh->GetNumMaterials(); ++slot)
		{
			TObjectPtr<UMaterialInstanceDynamic> const material = mesh->CreateDynamicMaterialInstance(slot);
			if (IsValid(material))
			{
				_skyMaterials.Add(material);
				_zenithColor = material->K2_GetVectorParameterValue(TEXT("Zenith color"));
				_horizonColor = material->K2_GetVectorParameterValue(TEXT("Horizon color"));
			}
		}
	}
	for (auto const& actor : _nightLights)
	{
		if (!actor.IsValid())
		{
			continue;
		}
		TArray<TObjectPtr<ULightComponent>> lights;
		actor.Get()->GetComponents(lights);
		for (auto const& light : lights)
		{
			light->SetMobility(EComponentMobility::Movable);
			_lampBindings.Add({light, light->Intensity});
		}
	}
	for (auto const& mesh : _nightWindows)
	{
		if (mesh.IsValid())
		{
			if (mesh.Get()->GetOwner()->ActorHasTag(TEXT("TODBrazier")))
			{
				// 받침을 관통한 풀이 바람에 흔들려 돌 표면이 움직이는 듯 보이지 않게 한다.
				auto const bounds = mesh.Get()->Bounds.GetBox();
				auto const extent = FVector(bounds.GetExtent().X + 35, bounds.GetExtent().Y + 35, 250);
				auto const center = FVector(bounds.GetCenter().X, bounds.GetCenter().Y, bounds.Min.Z);
				ALandscapeProxy::AddExclusionBox(mesh.Get()->GetOwner(), FBox::BuildAABB(center, extent));
			}
			for (int32 slot = 0; slot < mesh.Get()->GetNumMaterials(); ++slot)
			{
				_windowMaterials.Add(mesh.Get()->CreateDynamicMaterialInstance(slot));
			}
		}
	}
	for (auto const& mesh : _houseWindows)
	{
		if (mesh.IsValid())
		{
			for (int32 slot = 0; slot < mesh.Get()->GetNumMaterials(); ++slot)
			{
				_houseWindowMaterials.Add(mesh.Get()->CreateDynamicMaterialInstance(slot));
			}
		}
	}
    // 같은 수면 재질은 하나의 동적 인스턴스를 공유하고 시작할 때만 찾는다.
    TMap<TObjectPtr<UMaterialInterface>,TObjectPtr<UMaterialInstanceDynamic>> waterBindings;
    for (TActorIterator<AActor> actor(GetWorld()); actor; ++actor)
    {
        TInlineComponentArray<TObjectPtr<UMeshComponent>> components;
        actor->GetComponents(components);
        for (auto const& component : components)
        {
            for (int32 slot=0;slot<component->GetNumMaterials();++slot)
            {
                TObjectPtr<UMaterialInterface> const source = component->GetMaterial(slot);
                float marker = 0;
                if (!IsValid(source) || !source->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("TODFoamLighting")),marker))
                {
                    continue;
                }
                if (!waterBindings.Contains(source))
                {
                    TObjectPtr<UMaterialInstanceDynamic> const dynamic = UMaterialInstanceDynamic::Create(source,this);
                    waterBindings.Add(source,dynamic);
                    _waterMaterials.Add(dynamic);
                }
                component->SetMaterial(slot,waterBindings[source]);
            }
        }
    }
	_ready = true;
	ApplyEnvironment();
	UE_LOG(LogTemp, Display, TEXT("TOD 초기화: %s"), *GetDiagnostics());
}

void ATimeOfDayController::Tick(float const deltaSeconds)
{
	Super::Tick(deltaSeconds);
	_weather->Update(deltaSeconds);
	if (!_ready || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	GetClock()->Advance(deltaSeconds);
	_environmentElapsed += deltaSeconds;
	_captureElapsed += deltaSeconds;
	if (_environmentElapsed >= 0.1F)
	{
		_environmentElapsed = 0;
		ApplyEnvironment();
	}
	// 기존 SkySphere 경로에서는 캡처 요청을 제한하고 매 프레임 호출하지 않는다.
	auto const hour = GetClock()->GetHour();
	auto const difference = FMath::Abs(hour - _capturedHour);
	auto const weatherChanged = FMath::Abs(_weather->GetCloudWeight() - _capturedWeatherCloud) > .02F;
	if ((_captureDirty && _captureElapsed >= 0.5F) || (weatherChanged && _captureElapsed >= 1) || (_captureElapsed >= 5 && difference >= (1.0 / 6.0)))
	{
		_skyLight.Get()->GetLightComponent()->RecaptureSky();
		_captureElapsed = 0;
		_capturedHour = hour;
        _capturedWeatherCloud = _weather->GetCloudWeight();
		_captureDirty = false;
	}
}

float ATimeOfDayController::GetDaylight() const
{
	return _ready ? _profile->EvaluateDaylight(GetClock()->GetHour(), _active) : 1;
}

float ATimeOfDayController::GetLampWeight() const
{
	if (!_ready)
	{
		return 0;
	}
	auto const hour = GetClock()->GetHour();
	auto const on = _active[TEXT("LightsOn")];
	auto const off = _active[TEXT("LightsOff")];
	auto const fade = _active[TEXT("FadeMinutes")] / 60.0F;
	auto const nightPosition = FMath::Fmod(hour - on + 24, 24.0);
	auto const duration = off + 24 - on;
	if (nightPosition > duration)
	{
		return 0;
	}
	return FMath::SmoothStep(0.0F, fade, static_cast<float>(FMath::Min(nightPosition, duration - nightPosition)));
}

float ATimeOfDayController::GetWindowWeight() const
{
	if (!_ready)
	{
		return 0;
	}
	auto const hour = static_cast<float>(GetClock()->GetHour());
	auto const off = FMath::Clamp(_windowLightsOffHour, 0.5F, 5.0F);
	auto const fade = FMath::Min(off, FMath::Clamp(_windowFadeMinutes, 1.0F, 60.0F) / 60.0F);
	auto const awake = hour >= 12 ? 1.0F : 1 - FMath::SmoothStep(off - fade, off, hour);
	return GetLampWeight() * awake;
}

bool ATimeOfDayController::ApplySettings(TMap<FName, float> const& values, FString& error)
{
	if (!ValidateTODSettings(values, error))
	{
		return false;
	}
    bool skyChanged = false;
    for (auto const& pair : values)
    {
        if (!pair.Key.ToString().StartsWith(TEXT("Weather")) && !FMath::IsNearlyEqual(_active.FindRef(pair.Key), pair.Value))
        {
            skyChanged = true;
        }
    }
	_active = values;
	_weather->Configure(_active);
	if (IsValid(GetClock()))
	{
		GetClock()->Configure(values[TEXT("DayMinutes")], values[TEXT("Rate")]);
	}
	_captureDirty |= skyChanged;
	ApplyEnvironment();
	return true;
}

void ATimeOfDayController::ApplyEnvironment()
{
	if (!_ready)
	{
		return;
	}
	auto const hour = GetClock()->GetHour();
	auto const daylight = GetDaylight();
	auto const cloud = _weather->GetCloudWeight();
	auto const weatherLight = FMath::Lerp(1.0F, .48F, cloud);
	auto const weights = _profile->EvaluatePhases(hour, _active);
	auto const night = weights._night;
	auto const illumination = FMath::Clamp(daylight + (1 - daylight) * (weights._dawn * 0.6F + weights._dusk * 0.65F), 0.0F, 1.0F);
    _weather->SetLightWeight(FMath::Lerp(.35F, 1.0F, illumination));
	auto const blendColor = [&weights](FLinearColor const& day, FLinearColor const& dawn, FLinearColor const& dusk, FLinearColor const& dark)
	{
		return day * weights._day + dawn * weights._dawn + dusk * weights._dusk + dark * weights._night;
	};
	auto const normalized = (hour - _active[TEXT("Sunrise")]) / (_active[TEXT("Sunset")] - _active[TEXT("Sunrise")]);
	auto const sunset = _active[TEXT("Sunset")];
	auto const sunrise = _active[TEXT("Sunrise")];
	auto const phase = hour >= sunrise && hour <= sunset ? normalized * UE_DOUBLE_PI
		: UE_DOUBLE_PI + FMath::Fmod(hour - sunset + 24, 24.0) / (24 - sunset + sunrise) * UE_DOUBLE_PI;
	auto const altitude = FMath::Sin(phase) * 65.0;
	auto const yaw = _sunRotation.Yaw + (hour - 14) * 15 + _active[TEXT("SunYaw")];
	_sun.Get()->SetActorRotation(FRotator(-altitude, yaw, 0));
	TObjectPtr<ULightComponent> const sun = _sun.Get()->GetLightComponent();
	auto const sunColor = blendColor(_sunColor, GetTODColor(_active, TEXT("Sun"), TEXT("Dawn")), GetTODColor(_active, TEXT("Sun"), TEXT("Dusk")), _sunColor);
	// 광원 색은 저장 과정에서 잘릴 수 있으므로 초과 밝기는 광도에 반영한다.
	auto const sunGain = FMath::Max(1.0F, FMath::Max3(sunColor.R, sunColor.G, sunColor.B));
	sun->SetIntensity(_sunIntensity * _active[TEXT("SunScale")] * daylight * sunGain * weatherLight);
	sun->SetLightColor(sunColor / sunGain);
	_moon->SetActorRotation(FRotator(-FMath::Max(15.0, -altitude), yaw + 180, 0));
	_moon->GetLightComponent()->SetIntensity(_active[TEXT("MoonIntensity")] * night);
	TObjectPtr<USkyLightComponent> const sky = _skyLight.Get()->GetLightComponent();
	auto const nightTint = FMath::Lerp(FLinearColor::White, FLinearColor(0.3F, 0.45F, 1), _active[TEXT("NightBlue")]);
	auto const skyColor = blendColor(_skyColor, GetTODColor(_active, TEXT("Ambient"), TEXT("Dawn")), GetTODColor(_active, TEXT("Ambient"), TEXT("Dusk")), nightTint);
	auto const skyGain = FMath::Max(1.0F, FMath::Max3(skyColor.R, skyColor.G, skyColor.B));
	sky->SetIntensity(_skyIntensity * FMath::Lerp(_active[TEXT("SkyNightScale")], _active[TEXT("SkyDayScale")], illumination) * skyGain * FMath::Lerp(1.0F, .75F, cloud));
	sky->SetLightColor(skyColor / skyGain);
	if (_fog.IsValid())
	{
		TObjectPtr<UExponentialHeightFogComponent> const fog = _fog.Get()->GetComponent();
		fog->SetFogDensity(_fogDensity * FMath::Lerp(_active[TEXT("FogNightScale")], _active[TEXT("FogDayScale")], illumination) + cloud * _active[TEXT("WeatherFog")] * .02F);
		fog->SetFogInscatteringColor(blendColor(_fogColor, GetTODColor(_active, TEXT("Fog"), TEXT("Dawn")), GetTODColor(_active, TEXT("Fog"), TEXT("Dusk")), FLinearColor(0.008F, 0.015F, 0.04F)));
	}
	for (auto const& material : _skyMaterials)
	{
		material->SetVectorParameterValue(TEXT("Zenith color"), blendColor(_zenithColor, GetTODColor(_active, TEXT("Zenith"), TEXT("Dawn")), GetTODColor(_active, TEXT("Zenith"), TEXT("Dusk")), FLinearColor(0.001F, 0.003F, 0.015F)) * FMath::Lerp(1.0F, .78F, cloud));
		material->SetVectorParameterValue(TEXT("Horizon color"), blendColor(_horizonColor, GetTODColor(_active, TEXT("Horizon"), TEXT("Dawn")), GetTODColor(_active, TEXT("Horizon"), TEXT("Dusk")), FLinearColor(0.008F, 0.012F, 0.035F)) * FMath::Lerp(1.0F, .78F, cloud));
		material->SetVectorParameterValue(TEXT("Cloud color"), blendColor(FLinearColor::White, GetTODColor(_active, TEXT("Cloud"), TEXT("Dawn")), GetTODColor(_active, TEXT("Cloud"), TEXT("Dusk")), FLinearColor(0.02F, 0.025F, 0.04F)) * FMath::Lerp(1.0F, .78F, cloud));
		material->SetVectorParameterValue(TEXT("Light direction"), FLinearColor(_sun.Get()->GetActorForwardVector()));
		material->SetScalarParameterValue(TEXT("Sun brightness"), daylight * 50);
		material->SetScalarParameterValue(TEXT("Sun height"), altitude / 90.0);
		material->SetScalarParameterValue(TEXT("Stars brightness"), night * _active[TEXT("Stars")]);
		material->SetScalarParameterValue(TEXT("Cloud opacity"), FMath::Lerp(_active[TEXT("Clouds")], 1.0F, cloud));
	}
    for (auto const& water : _waterMaterials)
    {
        water->SetVectorParameterValue(TEXT("Foam color"),blendColor(FLinearColor::White,GetTODColor(_active,TEXT("Foam"),TEXT("Dawn")),GetTODColor(_active,TEXT("Foam"),TEXT("Dusk")),FLinearColor::White));
        water->SetScalarParameterValue(TEXT("TODFoamLighting"),_active[TEXT("WaterFoamLighting")]);
        water->SetScalarParameterValue(TEXT("TODFoamReflection"),_active[TEXT("WaterFoamReflection")]);
    }
	auto& settings = _environmentPostProcess->Settings;
	settings.bOverride_AutoExposureBias = true;
	settings.AutoExposureBias = _baseExposure + FMath::Lerp(_active[TEXT("NightExposure")], _active[TEXT("DayExposure")], illumination);
	// 카메라의 스타일 색 보정과 겹치는 속성은 여기서 쓰지 않는다.
	settings.bOverride_SceneColorTint = true;
	settings.SceneColorTint = FMath::Lerp(FLinearColor::White, nightTint, 0.15F * night);
	settings.bOverride_ColorSaturationShadows = true;
	auto const saturation = FMath::Lerp(1.0F, _active[TEXT("NightSaturation")], night);
	settings.ColorSaturationShadows = FVector4(saturation, saturation, saturation, 1);
	if (IsValid(_presentationDynamic))
	{
		// 발광 기반 카툰 재질도 같은 시간대 표현을 사용하고 HUD에는 영향을 주지 않는다.
		_presentationDynamic->SetVectorParameterValue(TEXT("FinalTint"), blendColor(FLinearColor::White, GetTODColor(_active, TEXT("Presentation"), TEXT("Dawn")), GetTODColor(_active, TEXT("Presentation"), TEXT("Dusk")), nightTint * _active[TEXT("NightBrightness")]) * FMath::Lerp(1.0F, .78F, cloud));
		_presentationDynamic->SetScalarParameterValue(TEXT("Saturation"), saturation);
		_presentationDynamic->SetScalarParameterValue(TEXT("FixturePreserve"), GetLampWeight() * _active[TEXT("LampScale")]);
		_presentationDynamic->SetScalarParameterValue(TEXT("WindowPreserve"), GetWindowWeight() * _active[TEXT("LampScale")]);
	}
	for (auto const& binding : _lampBindings)
	{
		binding._light->SetIntensity(binding._intensity * GetLampWeight() * _active[TEXT("LampScale")]);
	}
	for (auto const& material : _windowMaterials)
	{
		if (IsValid(material))
		{
			material->SetScalarParameterValue(TEXT("TODNightWeight"), GetLampWeight() * _active[TEXT("LampScale")]);
		}
	}
	// 창문은 가로등과 별도로 깊은 새벽에 소등한다.
	for (auto const& material : _houseWindowMaterials)
	{
		if (IsValid(material))
		{
			material->SetScalarParameterValue(TEXT("TODNightWeight"), GetWindowWeight() * _active[TEXT("LampScale")]);
		}
	}
}

FString ATimeOfDayController::GetDiagnostics() const
{
	return FString::Printf(TEXT("태양 %s · 하늘 %s · 안개 %s · 생활 광원 %d · 발광 재질 %d · 주택 창문 %d"),
		_sun.IsValid() ? TEXT("연결") : TEXT("없음"), _skySphere.IsValid() ? TEXT("연결") : TEXT("없음"),
		_fog.IsValid() ? TEXT("연결") : TEXT("없음"), _lampBindings.Num(), _windowMaterials.Num(), _houseWindowMaterials.Num()) + TEXT("\n") + _weather->GetDiagnostics();
}

bool ATimeOfDayController::SavePreset(FString const& path, TMap<FName, float> const& values, FString& error) const
{
	if (!ValidateTODSettings(values, error))
	{
		return false;
	}
	auto const root = MakeShared<FJsonObject>();
	root->SetStringField(TEXT("format"), TEXT("MMO.TimeOfDay"));
	root->SetNumberField(TEXT("version"), 7);
	root->SetStringField(TEXT("level"), UGameplayStatics::GetCurrentLevelName(this, true));
	auto const object = MakeShared<FJsonObject>();
	for (auto const& pair : values)
	{
		object->SetNumberField(pair.Key.ToString(), pair.Value);
	}
	root->SetObjectField(TEXT("settings"), object);
	FString json;
	if (!FJsonSerializer::Serialize(root, TJsonWriterFactory<>::Create(&json)) || !FFileHelper::SaveStringToFile(json, *path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		error = TEXT("TOD 파일을 저장하지 못했습니다.");
		return false;
	}
	return true;
}

bool ATimeOfDayController::LoadPreset(FString const& path, TMap<FName, float>& values, FString& error) const
{
	error.Reset();
	auto const size = IFileManager::Get().FileSize(*path);
	FString json;
	TSharedPtr<FJsonObject> root;
	if (size <= 0 || size > 65536 || !FFileHelper::LoadFileToString(json, *path)
		|| !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json), root) || !root.IsValid())
	{
		error = TEXT("TOD 파일을 읽지 못했거나 올바른 JSON이 아닙니다.");
		return false;
	}
	FString format;
	double version = 0;
	if (!root->TryGetStringField(TEXT("format"), format) || format != TEXT("MMO.TimeOfDay")
		|| !root->HasTypedField<EJson::Number>(TEXT("version")) || !root->TryGetNumberField(TEXT("version"), version) || (version != 1 && version != 2 && version != 3 && version != 4 && version != 5 && version != 6 && version != 7) || !root->HasTypedField<EJson::Object>(TEXT("settings")))
	{
		error = TEXT("지원하지 않는 TOD 파일 형식 또는 버전입니다.");
		return false;
	}
	auto const object = root->GetObjectField(TEXT("settings"));
	TMap<FName, float> candidate;
	for (auto const& pair : object->Values)
	{
		double number = 0;
		if (pair.Value->Type != EJson::Number || !pair.Value->TryGetNumber(number))
		{
			error = TEXT("TOD 설정은 숫자여야 합니다.");
			return false;
		}
		candidate.Add(FName(pair.Key), static_cast<float>(number));
	}
	if ((version == 1 && candidate.Num() != 23 && candidate.Num() != 52 && candidate.Num() != GetTODSettings().Num())
        || (version == 2 && candidate.Num() != 79)
        || (version == 3 && candidate.Num() != 94)
        || (version == 4 && candidate.Num() != 101)
        || (version == 5 && candidate.Num() != 105)
        || (version == 6 && candidate.Num() != 108)
        || !(version < 7 ? UpgradeTODSettings(candidate, error) : ValidateTODSettings(candidate, error)))
	{
		return false;
	}
	values = MoveTemp(candidate);
	return true;
}
