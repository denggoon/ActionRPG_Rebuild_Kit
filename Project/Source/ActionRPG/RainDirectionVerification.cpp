#include "WeatherPresentationComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

bool UWeatherPresentationComponent::VerifyRainDirection()
{
#if !UE_BUILD_SHIPPING
    auto const directory = FPaths::ProjectSavedDir() / TEXT("WeatherVerification");
    IFileManager::Get().MakeDirectory(*directory,true);
    TObjectPtr<UMaterialInterface> const source = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/Weather/M_RainDirectionProbe.M_RainDirectionProbe"));
    if (!IsValid(source))
    {
        return false;
    }
    TObjectPtr<UMaterialInstanceDynamic> const material = UMaterialInstanceDynamic::Create(source,this);
    TObjectPtr<UTextureRenderTarget2D> const target = NewObject<UTextureRenderTarget2D>(this);
    target->RenderTargetFormat = RTF_RGBA32f;
    target->bForceLinearGamma = true;
    target->InitAutoFormat(8,8);
    TArray<TSharedPtr<FJsonValue>> checks;
    bool passed = true;
    auto const record = [&](bool const success,FString const& label,double const error)
    {
        passed &= success;
        auto const entry = MakeShared<FJsonObject>();
        entry->SetStringField(TEXT("label"),label);
        entry->SetBoolField(TEXT("passed"),success);
        entry->SetNumberField(TEXT("error"),error);
        checks.Add(MakeShared<FJsonValueObject>(entry));
    };
    TArray<FRotator> const views = {FRotator(-25,0,0),FRotator(-45,45,0),FRotator(-60,90,0),FRotator(-75,180,0),FRotator(-89.9F,270,0),FRotator(-90,0,0),FRotator(-40,30,25),FRotator(-20,300,-20)};
    for (auto const& view : views)
    {
        auto const right = view.RotateVector(FVector::RightVector);
        auto const up = view.RotateVector(FVector::UpVector);
        auto const forward = view.Vector();
        for (auto const& wind : {FVector2D(0,0),FVector2D(60,0),FVector2D(0,400),FVector2D(-250,120)})
        {
            FVector const velocity(wind.X,wind.Y,-1800);
            material->SetVectorParameterValue(TEXT("Center"),FLinearColor::Black);
            material->SetVectorParameterValue(TEXT("ViewRight"),FLinearColor(right));
            material->SetVectorParameterValue(TEXT("ViewUp"),FLinearColor(up));
            material->SetVectorParameterValue(TEXT("RainVelocity"),FLinearColor(velocity));
            material->SetScalarParameterValue(TEXT("Size"),20);
            auto const sample = [&](FVector const& offset)
            {
                material->SetVectorParameterValue(TEXT("World"),FLinearColor(offset));
                UKismetRenderingLibrary::DrawMaterialToRenderTarget(this,target,material);
                auto const pixel = UKismetRenderingLibrary::ReadRenderTargetRawPixel(this,target,4,4,false);
                return FVector(pixel.R*2000.0-1000.0,pixel.G*2000.0-1000.0,pixel.B*2000.0-1000.0);
            };
            auto const upper = sample(up*10);
            auto const projected = FVector::VectorPlaneProject(velocity,forward);
            auto const expected = projected.SizeSquared() > .000001 ? -projected.GetSafeNormal() : up;
            auto const dot = FMath::Clamp(FVector::DotProduct(upper.GetSafeNormal(),expected),-1.0,1.0);
            auto const angle = FMath::RadiansToDegrees(FMath::Acos(dot));
            FString const context = view.ToString()+TEXT(" · 바람 ")+wind.ToString();
            record(FMath::IsFinite(angle) && upper.Size()>0 && angle < .05,TEXT("빗줄기 축과 낙하 방향 · ")+context,angle);
            auto const side = sample(right*1.2);
            auto const widthError = FMath::Abs(side.Size()-1.2);
            auto const orthogonalError = FMath::Abs(FVector::DotProduct(side.GetSafeNormal(),upper.GetSafeNormal()));
            record(widthError < .001 && orthogonalError < .001,TEXT("폭·긴 축의 직교 유지 · ")+context,FMath::Max(widthError,orthogonalError));
        }
    }
    auto const root = MakeShared<FJsonObject>();
    root->SetBoolField(TEXT("passed"),passed);
    root->SetArrayField(TEXT("checks"),checks);
    root->SetStringField(TEXT("method"),TEXT("실제 비 재질과 동일한 HLSL 원문을 GPU에서 실행하고 8개 카메라 자세 × 4개 바람의 축·폭을 측정"));
    FString json;
    FJsonSerializer::Serialize(root,TJsonWriterFactory<>::Create(&json));
    FFileHelper::SaveStringToFile(json,*(directory / TEXT("rain-direction.json")));
    return passed;
#else
    return true;
#endif
}
