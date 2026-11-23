#include "WaterInteractionVerificationComponent.h"
#include "WaterInteractionComponent.h"
#include "WeatherPresentationComponent.h"
#include "TimeOfDayController.h"
#include "TimeOfDayProfile.h"
#include "TimeOfDaySettingsWidget.h"
#include "TestLevelHUDWidget.h"
#include "Components/Button.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ScrollBox.h"
#include "Components/CheckBox.h"
#include "Components/SkeletalMeshComponent.h"
#include "CharacterLocomotionAnimInstance.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/UObjectIterator.h"
#include "Serialization/JsonReader.h"
#include "WorldTimeSubsystem.h"
#include "TestLevelCharacter.h"
#include "CharacterCombatComponent.h"
#include "ScreenshotModeComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

UWaterInteractionVerificationComponent::UWaterInteractionVerificationComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}
void UWaterInteractionVerificationComponent::Record(bool const passed,FString const& label)
{
    _passed &= passed;
    auto const entry = MakeShared<FJsonObject>();
    entry->SetBoolField(TEXT("passed"),passed);
    entry->SetStringField(TEXT("label"),label);
    _checks.Add(MakeShared<FJsonValueObject>(entry));
}
void UWaterInteractionVerificationComponent::Capture(FString const& name)
{
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("WaterVerification")/name,name==TEXT("WaterSettings.png"),false);
}
void UWaterInteractionVerificationComponent::Place()
{
    _character->GetCharacterMovement()->StopMovementImmediately();
    _character->SetActorLocation(_ground+FVector(0,0,_character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2));
    _character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}
void UWaterInteractionVerificationComponent::TickComponent(float const deltaSeconds,ELevelTick const tickType,FActorComponentTickFunction* const tickFunction)
{
    Super::TickComponent(deltaSeconds,tickType,tickFunction);
#if !UE_BUILD_SHIPPING
    _elapsed += deltaSeconds;
    if (_step==5 && _elapsed<=deltaSeconds*1.1F)
    {
        Place();
    }
    if (_step==4 && IsValid(_character))
    {
        _character->AddMovementInput(_direction,1);
        if (_observedNotifies!=_water->GetFootNotifyCount())
        {
            _observedNotifies = _water->GetFootNotifyCount();
            UE_LOG(LogTemp,Display,TEXT("발 접촉 진단: 알림 %d, 인물 %s, 왼발 %s, 오른발 %s"),_observedNotifies,*_character->GetActorLocation().ToString(),*_character->GetMesh()->GetSocketLocation(TEXT("LeftFoot")).ToString(),*_character->GetMesh()->GetSocketLocation(TEXT("RightFoot")).ToString());
        }
        if (_water->GetEmissionCount(2)==_before && _elapsed<3)
        {
            return;
        }
    }
    if (_step==7 && IsValid(_character) && _water->GetEmissionCount(4)==_beforeLanding && _elapsed<4)
    {
        return;
    }
    if (_step==12 && IsValid(_water) && _water->GetEmissionCount(6)==_before && _elapsed<3)
    {
        return;
    }
    float const wait = _step==0 ? 6 : _step==4 ? .35F : _step==6 ? .12F : _step==7 ? .01F : _step==8 ? .12F : _step==10 || _step==12 ? .18F : _step==2 || _step==3 ? 2 : 1;
    if (_elapsed<wait)
    {
        return;
    }
    _elapsed = 0;
    FString error;
    if (_step==0)
    {
        _character = Cast<ATestLevelCharacter>(GetOwner());
        // 숨긴 검증 창에서도 실제 이동 포즈와 알림을 계속 평가한다.
        _character->GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        _character->GetCharacterMovement()->MaxWalkSpeed = FParse::Param(FCommandLine::Get(),TEXT("VerifyWaterRun")) ? 720 : 180;
        for (TActorIterator<ATimeOfDayController> actor(GetWorld());actor;++actor)
        {
            _controller = *actor;
            break;
        }
        _water = IsValid(_controller) ? _controller->_weather->GetWaterInteraction() : nullptr;
        if (!IsValid(_water) || !_water->IsReady())
        {
            UE_LOG(LogTemp,Error,TEXT("수면 검증 자원이 준비되지 않았습니다."));
            FPlatformMisc::RequestExitWithStatus(false,1);
            return;
        }
        Record(_water->Verify(),TEXT("실제 수면 데이터·설정·풀 검사"));
        auto const directory = FPaths::ProjectSavedDir()/TEXT("WaterVerification");
        auto const file = directory/TEXT("Settings.json");
        auto saved = _controller->GetSettings();
        saved[TEXT("WaterRain")] = 1.7F;
        TMap<FName,float> loaded;
        Record(_controller->SavePreset(file,saved,error) && _controller->LoadPreset(file,loaded,error) && FMath::IsNearlyEqual(loaded[TEXT("WaterRain")],1.7F),TEXT("수면 설정의 새 버전 저장·불러오기"));
        auto invalid = saved;
        invalid[TEXT("WaterEnabled")] = .5F;
        Record(!ValidateTODSettings(invalid,error),TEXT("수면 사용 토글의 정수 검증"));
        invalid = saved;
        invalid[TEXT("WaterCharacter")] = .5F;
        Record(!ValidateTODSettings(invalid,error),TEXT("캐릭터 반응 토글의 정수 검증"));
        FString previousJson;
        FFileHelper::LoadFileToString(previousJson,*file);
        TSharedPtr<FJsonObject> previous;
        FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(previousJson),previous);
        if (previous.IsValid())
        {
            previous->SetNumberField(TEXT("version"),4);
            auto const oldWater = previous->GetObjectField(TEXT("settings"));
            for (FName const key : {FName(TEXT("WaterFootStrength")),FName(TEXT("WaterLandingStrength")),FName(TEXT("WaterDepthEnabled")),FName(TEXT("WaterDepthInfluence")),FName(TEXT("WaterJumpStrength")),FName(TEXT("WaterAttackStrength")),FName(TEXT("WaterDodgeStrength"))})
            {
                oldWater->RemoveField(key.ToString());
            }
            FJsonSerializer::Serialize(previous.ToSharedRef(),TJsonWriterFactory<>::Create(&previousJson));
            FFileHelper::SaveStringToFile(previousJson,*file);
            Record(_controller->LoadPreset(file,loaded,error) && loaded[TEXT("WaterRain")]==saved[TEXT("WaterRain")] && loaded[TEXT("WaterDepthEnabled")]==1 && loaded[TEXT("WaterFootStrength")]==1,TEXT("이전 버전 4의 물 설정을 보존하고 깊이·동작 기본값 보충"));
            previous->SetNumberField(TEXT("version"),3);
            auto const values = previous->GetObjectField(TEXT("settings"));
            for (auto const& setting : GetTODSettings())
            {
                if (setting._id.ToString().StartsWith(TEXT("Water")))
                {
                    values->RemoveField(setting._id.ToString());
                }
            }
            FJsonSerializer::Serialize(previous.ToSharedRef(),TJsonWriterFactory<>::Create(&previousJson));
            FFileHelper::SaveStringToFile(previousJson,*file);
            Record(_controller->LoadPreset(file,loaded,error) && loaded[TEXT("WaterEnabled")]==1 && loaded[TEXT("WaterRain")]==1 && loaded[TEXT("StartHour")]==saved[TEXT("StartHour")],TEXT("이전 버전 3의 TOD·색상·날씨를 보존하고 수면 기본값 보충"));
            values->RemoveField(TEXT("StartHour"));
            FJsonSerializer::Serialize(previous.ToSharedRef(),TJsonWriterFactory<>::Create(&previousJson));
            FFileHelper::SaveStringToFile(previousJson,*file);
            Record(!_controller->LoadPreset(file,loaded,error),TEXT("기존 항목이 누락된 이전 파일 거부"));
        }
        if (!_water->FindWalkableLocation(_ground))
        {
            FPlatformMisc::RequestExitWithStatus(false,1);
            return;
        }
        _original = _character->GetActorLocation();
        Place();
        auto camera = _character->GetCameraDefaults();
        camera[TEXT("Zoom")] = .15F;
        camera[TEXT("Pitch")] = 52;
        camera[TEXT("Fov")] = 45;
        camera[TEXT("OffsetX")] = -500;
        camera[TEXT("OffsetY")] = -500;
        camera[TEXT("OffsetZ")] = 700;
        camera[TEXT("TrackHorizontal")] = 0;
        camera[TEXT("TrackVertical")] = 0;
        Record(_character->ApplyCameraSettings(camera,error),TEXT("수면 예시 촬영 카메라 적용"));
        _character->FindComponentByClass<UScreenshotModeComponent>()->SetScreenshotActive(true);
        _controller->GetClock()->SetHour(14);
        _controller->GetClock()->SetPaused(true);
        auto settings = _controller->GetSettings();
        settings[TEXT("WeatherMode")] = 1;
        settings[TEXT("WeatherIntensity")] = 1;
        settings[TEXT("WeatherTransition")] = .1F;
        settings[TEXT("WeatherClouds")] = .3F;
        settings[TEXT("WeatherWindSpeed")] = 0;
        settings[TEXT("WeatherSnowCover")] = 0;
        settings[TEXT("WaterRain")] = 3;
        settings[TEXT("WaterSnow")] = 3;
        Record(_controller->ApplySettings(settings,error),TEXT("수면 강수 설정 적용"));
        _before = _water->GetEmissionCount(0);
    }
    else if (_step==1)
    {
        Record(_water->IsWet(),TEXT("걸을 수 있는 물에서 발 접촉 판정"));
    }
    else if (_step==2)
    {
        Record(_water->GetEmissionCount(0)>_before,TEXT("실제 비 상태에서 수면 반응 발생"));
        Capture(TEXT("RainWater.png"));
        auto settings = _controller->GetSettings();
        settings[TEXT("WeatherMode")] = 2;
        _controller->ApplySettings(settings,error);
        _before = _water->GetEmissionCount(1);
    }
    else if (_step==3)
    {
        Record(_water->GetEmissionCount(1)>_before,TEXT("실제 눈 상태에서 옅은 수면 접촉 발생"));
        Capture(TEXT("SnowWater.png"));
        auto settings = _controller->GetSettings();
        settings[TEXT("WeatherMode")] = 0;
        _controller->ApplySettings(settings,error);
        FVector found;
        FVector normal;
        for (int32 index=0;index<8;++index)
        {
            auto const angle = index*PI/4;
            auto const direction = FVector(FMath::Cos(angle),FMath::Sin(angle),0);
            if (_water->FindSurface(_ground+direction*200,found,normal))
            {
                _direction = direction;
                break;
            }
        }
        _before = _water->GetEmissionCount(2);
    }
    else if (_step==4)
    {
        Record(_water->GetEmissionCount(2)>_before,TEXT("실제 발 접촉 알림에 따른 발걸음 물튀김"));
        Record(_water->GetFootNotifyCount()>0 && !_water->GetFootSamples().IsEmpty(),TEXT("실제 이동 모션의 발 접촉 알림으로 수면 반응 발생"));
        bool aligned = true;
        for (auto const& sample : _water->GetFootSamples())
        {
            aligned &= FVector::Dist2D(sample._foot,sample._surface)<.01 && sample._delay<=.05F;
        }
        Record(aligned,TEXT("최종 발 포즈 위치와 수면 효과 위치 일치·알림 지연 50ms 이하"));
        Capture(TEXT("WalkingWater.png"));
    }
    else if (_step==5)
    {
        _before = _water->GetEmissionCount(3);
        _beforeLanding = _water->GetEmissionCount(4);
        _character->RequestJump();
    }
    else if (_step==6)
    {
        Record(_water->GetEmissionCount(3)>_before,TEXT("실제 점프 도약 시 물튀김"));
        _character->StopJumping();
        Capture(TEXT("JumpWater.png"));
    }
    else if (_step==7)
    {
        Record(_water->GetEmissionCount(4)>_beforeLanding,TEXT("실제 하강·수면 재접촉 시 큰 물튀김"));
    }
    else if (_step==8)
    {
        Capture(TEXT("LandingWater.png"));
    }
    else if (_step==9)
    {
        Place();
        _before = _water->GetEmissionCount(5);
        Record(_character->RequestDodge(_direction,false),TEXT("실제 물 위에서 회피 동작 시작"));
    }
    else if (_step==10)
    {
        Record(_water->GetEmissionCount(5)>_before,TEXT("회피 상태 변화에 따른 물튀김"));
        Capture(TEXT("DodgeWater.png"));
    }
    else if (_step==11)
    {
        Place();
        _before = _water->GetEmissionCount(6);
        Record(_character->RequestAttack(),TEXT("실제 물 위에서 공격 동작 시작"));
    }
    else if (_step==12)
    {
        Record(_water->GetEmissionCount(6)>_before,TEXT("공격 디딤 알림에 따른 방향성 수면 반응"));
        Capture(TEXT("AttackWater.png"));
    }
    else if (_step==13)
    {
        _character->FindComponentByClass<UCharacterCombatComponent>()->CancelAttack();
        _character->SetActorLocation(_original);
        _character->GetCharacterMovement()->StopMovementImmediately();
    }
    else if (_step==14)
    {
        Record(!_water->IsWet(),TEXT("물 밖의 원래 육지에서 수면 접촉 제외"));
        _bridge = GetWorld()->SpawnActor<AActor>();
        TObjectPtr<UBoxComponent> const box = NewObject<UBoxComponent>(_bridge);
        _bridge->SetRootComponent(box);
        box->SetBoxExtent(FVector(120,120,8));
        box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        box->SetCollisionResponseToAllChannels(ECR_Block);
        box->RegisterComponent();
        FVector surface;
        FVector normal;
        _water->FindSurface(_ground,surface,normal);
        _bridge->SetActorLocation(surface+FVector(0,0,150));
        _character->SetActorLocation(surface+FVector(0,0,158+_character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2));
        _character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        _before = _water->GetEmissionCount(2);
        Record(!_water->Emit(surface,0,1),TEXT("지붕·다리 아래에서 강수 수면 반응 제외"));
    }
    else if (_step==15)
    {
        Record(!_water->IsWet() && _water->GetEmissionCount(2)==_before,TEXT("물 위의 다리에서는 발걸음 물 반응 제외"));
        _bridge->Destroy();
        Place();
        auto settings = _controller->GetSettings();
        settings[TEXT("WaterEnabled")] = 0;
        _controller->ApplySettings(settings,error);
    }
    else if (_step==16)
    {
        Record(_water->GetActiveDroplets()==0 && !_water->IsWet(),TEXT("전체 효과 끄기가 남은 물방울과 접촉 상태 정리"));
        _character->FindComponentByClass<UScreenshotModeComponent>()->SetScreenshotActive(false);
        for (TObjectIterator<UTestLevelHUDWidget> hud;hud;++hud)
        {
            if (hud->GetWorld()==GetWorld() && hud->IsVisible())
            {
                TObjectPtr<UButton> const button = Cast<UButton>(hud->WidgetTree->FindWidget(TEXT("TODSettingsEntry")));
                if (IsValid(button))
                {
                    button->OnClicked.Broadcast();
                }
            }
        }
        bool controls = false;
        for (TObjectIterator<UTimeOfDaySettingsWidget> widget;widget;++widget)
        {
            if (widget->GetWorld()==GetWorld() && widget->IsVisible())
            {
                widget->Execute(TEXT("WeatherTab"));
                controls = IsValid(widget->WidgetTree->FindWidget(TEXT("WaterEnabledToggle"))) && IsValid(widget->WidgetTree->FindWidget(TEXT("WaterCharacterToggle")));
                widget->WidgetTree->ForEachWidget([](TObjectPtr<UWidget> const item)
                {
                    if (TObjectPtr<UScrollBox> const scroll = Cast<UScrollBox>(item); IsValid(scroll))
                    {
                        scroll->ScrollToEnd();
                    }
                });
            }
        }
        Record(controls,TEXT("날씨 패널에 수면·캐릭터 반응 토글 표시"));
    }
    else if (_step==17)
    {
        Capture(TEXT("WaterSettings.png"));
    }
    else if (_step==18)
    {
        auto const report = MakeShared<FJsonObject>();
        report->SetBoolField(TEXT("passed"),_passed);
        report->SetArrayField(TEXT("checks"),_checks);
        auto const counts = MakeShared<FJsonObject>();
        for (int32 index=0;index<7;++index)
        {
            counts->SetNumberField(FString::FromInt(index),_water->GetEmissionCount(index));
        }
        report->SetObjectField(TEXT("emissions"),counts);
        TArray<TSharedPtr<FJsonValue>> footSamples;
        for (auto const& sample : _water->GetFootSamples())
        {
            auto const entry = MakeShared<FJsonObject>();
            entry->SetStringField(TEXT("foot"),sample._foot.ToString());
            entry->SetStringField(TEXT("surface"),sample._surface.ToString());
            entry->SetNumberField(TEXT("depth_cm"),sample._depth);
            entry->SetNumberField(TEXT("leg_length_cm"),sample._legLength);
            entry->SetNumberField(TEXT("notify_delay_seconds"),sample._delay);
            entry->SetNumberField(TEXT("side"),sample._side);
            footSamples.Add(MakeShared<FJsonValueObject>(entry));
        }
        report->SetArrayField(TEXT("foot_contacts"),footSamples);
        report->SetNumberField(TEXT("foot_notify_count"),_water->GetFootNotifyCount());
        report->SetStringField(TEXT("walkable_ground"),_ground.ToString());
        FString json;
        FJsonSerializer::Serialize(report,TJsonWriterFactory<>::Create(&json));
        FFileHelper::SaveStringToFile(json,*(FPaths::ProjectSavedDir()/TEXT("WaterVerification/runtime.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FPlatformMisc::RequestExitWithStatus(false,_passed ? 0 : 1);
    }
    ++_step;
#endif
}
