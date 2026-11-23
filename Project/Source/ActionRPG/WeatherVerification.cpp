#include "TimeOfDaySettingsWidget.h"
#include "TimeOfDayController.h"
#include "TimeOfDayProfile.h"
#include "WeatherPresentationComponent.h"
#include "WorldTimeSubsystem.h"
#include "TestLevelHUDWidget.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include <limits>

bool UTimeOfDaySettingsWidget::VerifyWeatherSettings()
{
#if !UE_BUILD_SHIPPING
    auto const directory = FPaths::ProjectSavedDir() / TEXT("WeatherVerification");
    IFileManager::Get().MakeDirectory(*directory, true);
    TArray<TSharedPtr<FJsonValue>> checks;
    bool passed = true;
    auto const record = [&](bool const success, FString const& name)
    {
        passed &= success;
        auto const entry = MakeShared<FJsonObject>();
        entry->SetStringField(TEXT("label"), name);
        entry->SetBoolField(TEXT("passed"), success);
        checks.Add(MakeShared<FJsonValueObject>(entry));
    };
    auto const original = _controller->GetSettings();
    FString error;
    record(_controller->_weather->IsReady(), TEXT("Niagara와 날씨 재질 에셋 연결"));
    auto candidate = GetTODDefaults();
    candidate[TEXT("WeatherMode")] = 1;
    candidate[TEXT("WeatherIntensity")] = .8F;
    record(_controller->ApplySettings(candidate, error), TEXT("비 프로파일 적용"));
    auto invalid = candidate;
    invalid[TEXT("WeatherIntensity")] = std::numeric_limits<float>::quiet_NaN();
    record(!_controller->ApplySettings(invalid, error) && _controller->GetSettings().OrderIndependentCompareEqual(candidate), TEXT("유효하지 않은 수치 거부 및 기존 설정 보존"));
    for (auto const key : {FName(TEXT("WeatherMode")), FName(TEXT("WeatherShelter")), FName(TEXT("WeatherQuality"))})
    {
        invalid = candidate;
        invalid[key] = .5F;
        record(!ValidateTODSettings(invalid, error), key.ToString() + TEXT(" 정수가 아닌 값 거부"));
    }
    auto const file = directory / TEXT("WeatherPreset.json");
    TMap<FName, float> loaded;
    record(_controller->SavePreset(file, candidate, error) && _controller->LoadPreset(file, loaded, error) && loaded.OrderIndependentCompareEqual(candidate), TEXT("현재 버전 JSON 저장·불러오기 왕복"));
    for (int32 const version : {1,2})
    {
        auto legacy = GetTODDefaults();
        for (auto const& setting : GetTODSettings())
        {
            if (setting._group == TEXT("날씨"))
            {
                legacy.Remove(setting._id);
            }
        }
        // 과거 형식에는 새 수면 전용 항목이 없었다.
        legacy.Remove(TEXT("WaterFoamLighting"));
        legacy.Remove(TEXT("WaterFoamReflection"));
        for (auto const phase : {FName(TEXT("Dawn")),FName(TEXT("Dusk"))})
        {
            for (TCHAR const channel : {TEXT('R'),TEXT('G'),TEXT('B'),TEXT('I')})
            {
                legacy.Remove(TODColorChannel(TODColorKey(TEXT("Foam"),phase),channel));
            }
        }
        if (version == 1)
        {
            for (auto const& color : GetTODColors())
            {
                for (auto const phase : {FName(TEXT("Dawn")), FName(TEXT("Dusk"))})
                {
                    for (TCHAR const channel : {TEXT('R'),TEXT('G'),TEXT('B'),TEXT('I')})
                    {
                        legacy.Remove(TODColorChannel(TODColorKey(color._id,phase),channel));
                    }
                }
            }
        }
        auto const root = MakeShared<FJsonObject>();
        root->SetStringField(TEXT("format"),TEXT("MMO.TimeOfDay"));
        root->SetNumberField(TEXT("version"),version);
        auto const settings = MakeShared<FJsonObject>();
        for (auto const& entry : legacy)
        {
            settings->SetNumberField(entry.Key.ToString(),entry.Value);
        }
        root->SetObjectField(TEXT("settings"),settings);
        FString json;
        FJsonSerializer::Serialize(root,TJsonWriterFactory<>::Create(&json));
        FFileHelper::SaveStringToFile(json,*file);
        record(_controller->LoadPreset(file,loaded,error) && loaded.OrderIndependentCompareEqual(GetTODDefaults()), FString::Printf(TEXT("버전 %d 기존 파일은 맑음 기본값으로 호환"),version));
    }
    _candidate = candidate;
    _defaultSelected = false;
    Execute(TEXT("Default"));
    record(_controller->GetSettings().OrderIndependentCompareEqual(_controller->GetDefaults()),TEXT("A 패키지 기본 표시"));
    Execute(TEXT("Candidate"));
    record(_controller->GetSettings().OrderIndependentCompareEqual(candidate),TEXT("B 날씨 편집값 복구"));
    Execute(TEXT("SnowWeather"));
    record(_controller->GetSettings()[TEXT("WeatherMode")] == 2,TEXT("눈 빠른 선택"));
    Execute(TEXT("ClearWeather"));
    record(_controller->GetSettings()[TEXT("WeatherMode")] == 0,TEXT("맑음 빠른 선택"));
    _controller->ApplySettings(original,error);
    _candidate = original;
    auto const result = MakeShared<FJsonObject>();
    result->SetBoolField(TEXT("passed"),passed);
    result->SetArrayField(TEXT("checks"),checks);
    FString json;
    FJsonSerializer::Serialize(result,TJsonWriterFactory<>::Create(&json));
    FFileHelper::SaveStringToFile(json,*(directory / TEXT("settings.json")));
    return passed;
#else
    return true;
#endif
}

void UTestLevelHUDWidget::VerifyWeather(float const deltaSeconds)
{
#if !UE_BUILD_SHIPPING
    _todCheckElapsed += deltaSeconds;
    if (_todCheckElapsed < (_todCheckStep == 0 ? 8.0F : 4.0F))
    {
        return;
    }
    _todCheckElapsed = 0;
    auto const directory = FPaths::ProjectSavedDir() / TEXT("WeatherVerification");
    TObjectPtr<ATimeOfDayController> controller;
    for (TActorIterator<ATimeOfDayController> actor(GetWorld());actor;++actor)
    {
        controller = *actor;
        break;
    }
    if (!IsValid(controller) || !IsValid(_todSettings))
    {
        FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
    auto const weather = controller->_weather;
    FString error;
    if (_todCheckStep == 0)
    {
        _todCheckPassed = _todSettings->VerifyWeatherSettings();
        _todCheckPassed &= controller->_weather->VerifyFieldMotion();
        controller->GetClock()->SetHour(14);
        controller->GetClock()->SetPaused(true);
        ToggleTODSettings();
        _todSettings->Execute(TEXT("WeatherTab"));
    }
    else if (_todCheckStep == 1)
    {
        FScreenshotRequest::RequestScreenshot(directory / TEXT("WeatherPanel.png"), true, false);
        auto values = controller->GetSettings();
        values[TEXT("WeatherMode")] = 1;
        values[TEXT("WeatherIntensity")] = 1;
        values[TEXT("WeatherQuality")] = 2;
        values[TEXT("WeatherWindSpeed")] = 0;
        values[TEXT("WeatherSnowSize")] = 10;
        values[TEXT("WeatherRainLength")] = 40;
        values[TEXT("WeatherShelter")] = 1;
        values[TEXT("WeatherTransition")] = .5F;
        _todCheckPassed &= controller->ApplySettings(values,error);
    }
    else if (_todCheckStep == 2)
    {
        _todCheckPassed &= weather->GetRainWeight() > .5F && weather->GetSnowWeight() < .01F && weather->GetActiveParticleCount() > 0;
        _todCheckPassed &= weather->VerifyRoofDepth();
        FFileHelper::SaveStringToFile(weather->GetDiagnostics(), *(directory / TEXT("rain-state.txt")));
        FScreenshotRequest::RequestScreenshot(directory / TEXT("Rain.png"), false, false);
    }
    else if (_todCheckStep == 3)
    {
        auto values = controller->GetSettings();
        values[TEXT("WeatherMode")] = 2;
        controller->ApplySettings(values,error);
    }
    else if (_todCheckStep == 4)
    {
        _todCheckPassed &= weather->GetSnowWeight() > .5F && weather->GetRainWeight() < .01F && weather->GetActiveParticleCount() > 0;
        FFileHelper::SaveStringToFile(weather->GetDiagnostics(), *(directory / TEXT("snow-state.txt")));
        FScreenshotRequest::RequestScreenshot(directory / TEXT("Snow.png"),false,false);
    }
    else if (_todCheckStep == 5)
    {
        ExecuteAction(TEXT("TogglePortraitMode"),TEXT(""),0);
    }
    else if (_todCheckStep == 6)
    {
        FScreenshotRequest::RequestScreenshot(directory / TEXT("WeatherPortrait.png"),true,false);
    }
    else if (_todCheckStep == 7)
    {
        auto values = controller->GetSettings();
        values[TEXT("WeatherMode")] = 0;
        controller->ApplySettings(values,error);
    }
    else if (_todCheckStep == 8)
    {
        _todCheckPassed &= weather->GetSnowWeight() < .01F && weather->GetRainWeight() < .01F && weather->GetActiveParticleCount() == 0;
        FScreenshotRequest::RequestScreenshot(directory / TEXT("Clear.png"),false,false);
    }
    else if (_todCheckStep == 9)
    {
        weather->SpawnVerificationRoof();
    }
    else if (_todCheckStep == 10)
    {
        _todCheckPassed &= weather->VerifyRoofDepth();
    }
    else
    {
        auto const root = MakeShared<FJsonObject>();
        root->SetBoolField(TEXT("passed"),_todCheckPassed);
        root->SetStringField(TEXT("diagnostics"),weather->GetDiagnostics());
        root->SetNumberField(TEXT("captures"),5);
        FString json;
        FJsonSerializer::Serialize(root,TJsonWriterFactory<>::Create(&json));
        FFileHelper::SaveStringToFile(json,*(directory / TEXT("runtime.json")));
        FPlatformMisc::RequestExitWithStatus(false,_todCheckPassed ? 0 : 1);
    }
    ++_todCheckStep;
#endif
}
