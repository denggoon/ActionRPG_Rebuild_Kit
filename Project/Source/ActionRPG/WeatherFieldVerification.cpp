#include "WeatherPresentationComponent.h"
#include "TestLevelHUDWidget.h"
#include "TestLevelCharacter.h"
#include "TimeOfDayController.h"
#include "WorldTimeSubsystem.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"

bool UWeatherPresentationComponent::VerifyFieldMotion()
{
#if !UE_BUILD_SHIPPING
    auto const directory = FPaths::ProjectSavedDir() / TEXT("WeatherVerification");
    IFileManager::Get().MakeDirectory(*directory,true);
    TObjectPtr<UMaterialInterface> const source = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/Weather/M_WeatherFieldProbe.M_WeatherFieldProbe"));
    if (!IsValid(source))
    {
        return false;
    }
    TObjectPtr<UMaterialInstanceDynamic> const material = UMaterialInstanceDynamic::Create(source,this);
    TObjectPtr<UTextureRenderTarget2D> const target = NewObject<UTextureRenderTarget2D>(this);
    target->RenderTargetFormat = RTF_RGBA32f;
    target->bForceLinearGamma = true;
    target->InitAutoFormat(8,8);
    auto const sample = [&](FVector const& seed,FVector const& origin,float const seconds,FVector2D const& wind,bool const snow)
    {
        material->SetVectorParameterValue(TEXT("Center"),FLinearColor(seed+origin));
        material->SetVectorParameterValue(TEXT("Origin"),FLinearColor(origin));
        material->SetVectorParameterValue(TEXT("WindOffset"),FLinearColor(wind.X,wind.Y,0,0));
        material->SetScalarParameterValue(TEXT("Elapsed"),seconds);
        material->SetScalarParameterValue(TEXT("Snow"),snow ? 1 : 0);
        UKismetRenderingLibrary::DrawMaterialToRenderTarget(this,target,material);
        auto const pixel = UKismetRenderingLibrary::ReadRenderTargetRawPixel(this,target,4,4,false);
        return FVector(pixel.R*200000.0-100000.0,pixel.G*200000.0-100000.0,pixel.B*200000.0-100000.0);
    };
    TArray<TSharedPtr<FJsonValue>> checks;
    bool passed = true;
    auto const record = [&](bool const success,FString const& name,double const error)
    {
        passed &= success;
        auto const entry = MakeShared<FJsonObject>();
        entry->SetStringField(TEXT("label"),name);
        entry->SetBoolField(TEXT("passed"),success);
        entry->SetNumberField(TEXT("error_cm"),error);
        checks.Add(MakeShared<FJsonValueObject>(entry));
    };
    FVector const seed(100,200,1000);
    for (bool const snow : {false,true})
    {
        FString const name = snow ? TEXT("눈") : TEXT("비");
        auto const baseline = sample(seed,FVector::ZeroVector,2,FVector2D::ZeroVector,snow);
        // 생성기와 카메라가 함께 움직여도 같은 입자의 월드 위치는 유지되어야 한다.
        for (auto const& movement : {FVector(150,0,0),FVector(-150,0,0),FVector(0,200,0),FVector(0,-200,0),FVector(100,-100,100),FVector(-100,100,-100)})
        {
            auto const moved = sample(seed,movement,2,FVector2D::ZeroVector,snow);
            auto const error = FVector::Distance(baseline,moved);
            record(error < .15,name + TEXT(" 카메라 원점 변경 ") + movement.ToString(),error);
        }
        auto const after = sample(seed,FVector(150,0,0),2.5F,FVector2D::ZeroVector,snow);
        auto const expected = snow ? -85.0 : -900.0;
        auto const fallError = FMath::Abs(after.Z-baseline.Z-expected);
        record(fallError < .15,name+TEXT(" 이동 중에도 낙하 속도 유지"),fallError);
        auto const windy = sample(seed,FVector(150,0,0),2,FVector2D(60,-30),snow);
        auto const windError = FVector::Distance(windy-baseline,FVector(60,-30,0));
        record(windError < .15,name+TEXT(" 바람 이동량만 궤적에 추가"),windError);
        auto const beforeWrap = sample(seed,FVector::ZeroVector,299.99F,FVector2D::ZeroVector,snow);
        auto const afterWrap = sample(seed,FVector::ZeroVector,.01F,FVector2D::ZeroVector,snow);
        auto const timeError = FMath::Abs(afterWrap.Z-beforeWrap.Z-(snow ? -3.4 : -36.0));
        record(timeError < .2,name+TEXT(" 시간 순환에서 낙하 연속성"),timeError);
    }
    auto const root = MakeShared<FJsonObject>();
    root->SetBoolField(TEXT("passed"),passed);
    root->SetArrayField(TEXT("checks"),checks);
    root->SetStringField(TEXT("method"),TEXT("실제 강수와 동일한 HLSL 원문을 GPU 재질로 실행하고 부동소수점 렌더 타깃의 월드 좌표를 읽어 비교"));
    FString json;
    FJsonSerializer::Serialize(root,TJsonWriterFactory<>::Create(&json));
    FFileHelper::SaveStringToFile(json,*(directory / TEXT("motion.json")));
    return passed;
#else
    return true;
#endif
}

void UTestLevelHUDWidget::VerifySnowMovement(float const deltaSeconds)
{
#if !UE_BUILD_SHIPPING
    TObjectPtr<ATestLevelCharacter> const character = Cast<ATestLevelCharacter>(GetOwningPlayerPawn());
    if (!IsValid(character))
    {
        return;
    }
    auto const rain = FParse::Param(FCommandLine::Get(),TEXT("VerifyRainDirection"));
    character->SetVirtualMovementInput(FVector2D(_todCheckStep == 2 ? 1 : _todCheckStep == 3 ? -1 : 0,0));
    if (_todCheckStep == 5 || _todCheckStep == 6)
    {
        character->RotateCamera((_todCheckStep == 5 ? 3 : -3)*deltaSeconds,0);
    }
    _todCheckElapsed += deltaSeconds;
    if (_todCheckElapsed < (_todCheckStep == 0 ? 8.0F : 2.5F))
    {
        return;
    }
    _todCheckElapsed = 0;
    TObjectPtr<ATimeOfDayController> controller;
    for (TActorIterator<ATimeOfDayController> actor(GetWorld());actor;++actor)
    {
        controller = *actor;
        break;
    }
    if (!IsValid(controller))
    {
        FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
    auto const directory = FPaths::ProjectSavedDir() / TEXT("WeatherVerification");
    if (_todCheckStep == 0)
    {
        _todCheckPassed = controller->_weather->VerifyFieldMotion();
        _todCheckPassed &= controller->_weather->VerifyRainDirection();
        controller->GetClock()->SetHour(14);
        controller->GetClock()->SetPaused(true);
        auto settings = controller->GetSettings();
        settings[TEXT("WeatherMode")] = rain ? 1 : 2;
        settings[TEXT("WeatherIntensity")] = 1;
        settings[TEXT("WeatherTransition")] = .1F;
        settings[TEXT("WeatherWindSpeed")] = 0;
        settings[TEXT("WeatherQuality")] = 2;
        FString error;
        _todCheckPassed &= controller->ApplySettings(settings,error);
        SetRenderOpacity(0);
    }
    else if (_todCheckStep < 8)
    {
        auto const location = character->GetActorLocation();
        auto const yaw = GetOwningPlayer()->PlayerCameraManager->GetCameraRotation().Yaw;
        auto const movement = location-_snowMotionPrevious;
        if (_todCheckStep == 2)
        {
            _todCheckPassed &= movement.Size2D() > 50;
            _snowMotionDirection = movement.GetSafeNormal2D();
        }
        else if (_todCheckStep == 3)
        {
            _todCheckPassed &= FVector::DotProduct(movement.GetSafeNormal2D(),_snowMotionDirection) < -.5;
        }
        else if (_todCheckStep == 4)
        {
            _todCheckPassed &= character->GetVelocity().Size2D() < 5;
        }
        else if (_todCheckStep == 5 || _todCheckStep == 6)
        {
            _todCheckPassed &= FMath::Abs(FMath::FindDeltaAngleDegrees(_snowMotionYaw,yaw)) > 10;
        }
        auto const entry = MakeShared<FJsonObject>();
        entry->SetNumberField(TEXT("stage"),_todCheckStep);
        entry->SetStringField(TEXT("character"),location.ToString());
        entry->SetStringField(TEXT("camera"),GetOwningPlayer()->PlayerCameraManager->GetCameraLocation().ToString());
        entry->SetNumberField(TEXT("yaw"),yaw);
        entry->SetNumberField(TEXT("speed"),character->GetVelocity().Size2D());
        entry->SetNumberField(TEXT("wind_speed"),controller->GetSettings()[TEXT("WeatherWindSpeed")]);
        _snowMotionRecords.Add(MakeShared<FJsonValueObject>(entry));
        _snowMotionPrevious = location;
        _snowMotionYaw = yaw;
        FScreenshotRequest::RequestScreenshot(directory / FString::Printf(TEXT("%s%02d.png"),rain ? TEXT("RainMotion") : TEXT("Motion"),_todCheckStep),false,false);
        if (rain && _todCheckStep == 4)
        {
            auto settings = controller->GetSettings();
            settings[TEXT("WeatherWindSpeed")] = 200;
            settings[TEXT("WeatherWindDirection")] = 0;
            FString error;
            _todCheckPassed &= controller->ApplySettings(settings,error);
        }
    }
    else
    {
        character->SetVirtualMovementInput(FVector2D::ZeroVector);
        auto const root = MakeShared<FJsonObject>();
        root->SetBoolField(TEXT("passed"),_todCheckPassed);
        root->SetArrayField(TEXT("stages"),_snowMotionRecords);
        FString json;
        FJsonSerializer::Serialize(root,TJsonWriterFactory<>::Create(&json));
        FFileHelper::SaveStringToFile(json,*(directory / (rain ? TEXT("rain-movement.json") : TEXT("movement.json"))));
        FPlatformMisc::RequestExitWithStatus(false,_todCheckPassed ? 0 : 1);
    }
    ++_todCheckStep;
#endif
}
