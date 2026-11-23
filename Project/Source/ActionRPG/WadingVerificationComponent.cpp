#include "WadingVerificationComponent.h"
#include "WadingMovementComponent.h"
#include "WaterInteractionComponent.h"
#include "WaterSurfaceData.h"
#include "WaterContactProfile.h"
#include "TestLevelCharacter.h"
#include "CharacterCombatComponent.h"
#include "TimeOfDayController.h"
#include "TimeOfDayProfile.h"
#include "WeatherPresentationComponent.h"
#include "WorldTimeSubsystem.h"
#include "ScreenshotModeComponent.h"
#include "TimeOfDaySettingsWidget.h"
#include "TestLevelHUDWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CheckBox.h"
#include "Components/SpinBox.h"
#include "Components/ExpandableArea.h"
#include "Components/ScrollBox.h"
#include "UObject/UObjectIterator.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonReader.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

UWadingVerificationComponent::UWadingVerificationComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}
void UWadingVerificationComponent::Record(bool const passed,FString const& label)
{
    _passed &= passed;
    auto const entry = MakeShared<FJsonObject>();
    entry->SetBoolField(TEXT("passed"),passed);
    entry->SetStringField(TEXT("label"),label);
    _checks.Add(MakeShared<FJsonValueObject>(entry));
    UE_LOG(LogTemp,Display,TEXT("수중 검사: %s = %d"),*label,passed);
}
void UWadingVerificationComponent::Place(float const ratio)
{
    _character->FindComponentByClass<UCharacterCombatComponent>()->CancelAttack();
    auto& movement = *_character->GetCharacterMovement();
    movement.StopMovementImmediately();
    // 검증 바닥을 옮기기 전에 이동 기반을 끊어 바닥 변위가 두 번 적용되지 않게 한다.
    _character->SetBase(TObjectPtr<UPrimitiveComponent>().Get());
    movement.SetMovementMode(MOVE_None);
    auto const height = _surface.Z-ratio*_movement->GetWaistHeight();
    _floor->SetWorldLocation(FVector(_surface.X,_surface.Y,height-5));
    _character->SetActorLocation(FVector(_surface.X,_surface.Y,height+_character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+1));
    movement.SetMovementMode(MOVE_Walking);
    _start = _character->GetActorLocation();
}
void UWadingVerificationComponent::Capture(FString const& name)
{
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("WadingVerification")/(name+TEXT(".png")),name==TEXT("Settings"),false);
}
void UWadingVerificationComponent::Finish()
{
    auto const report = MakeShared<FJsonObject>();
    report->SetBoolField(TEXT("passed"),_passed);
    report->SetArrayField(TEXT("checks"),_checks);
    report->SetNumberField(TEXT("water_distance_cm"),_waterDistance);
    report->SetNumberField(TEXT("dry_distance_cm"),_dryDistance);
    report->SetNumberField(TEXT("waist_height_cm"),_movement->GetWaistHeight());
    TArray<TSharedPtr<FJsonValue>> actions;
    for (auto const& sample : _water->GetActionSamples())
    {
        auto const entry = MakeShared<FJsonObject>();
        entry->SetNumberField(TEXT("kind"),sample._kind);
        entry->SetNumberField(TEXT("radius_cm"),sample._radius);
        entry->SetNumberField(TEXT("droplets"),sample._droplets);
        entry->SetNumberField(TEXT("depth_cm"),sample._depth);
        actions.Add(MakeShared<FJsonValueObject>(entry));
    }
    report->SetArrayField(TEXT("actions"),actions);
    auto const directory = FPaths::ProjectSavedDir()/TEXT("WadingVerification");
    IFileManager::Get().MakeDirectory(*directory,true);
    FString json;
    FJsonSerializer::Serialize(report,TJsonWriterFactory<>::Create(&json));
    FFileHelper::SaveStringToFile(json,*(directory/TEXT("results.json")));
    _movement->SetTuning(_savedEnabled,_savedWaist,_savedTransition,true);
    _platform->Destroy();
    FPlatformMisc::RequestExitWithStatus(false,_passed ? 0 : 1);
}
void UWadingVerificationComponent::TickComponent(float const deltaSeconds,ELevelTick const tickType,FActorComponentTickFunction* const tickFunction)
{
    Super::TickComponent(deltaSeconds,tickType,tickFunction);
#if !UE_BUILD_SHIPPING
    _elapsed += deltaSeconds;
    if ((_stage==6 || _stage==8) && IsValid(_character))
    {
        _character->AddMovementInput(_travelDirection,1);
    }
    if (_stage==12 && _water->GetEmissionCount(4)==_landing && _elapsed<4)
    {
        return;
    }
    if (_stage==15 && _elapsed<3)
    {
        if (_water->GetEmissionCount(6)==_before)
        {
            return;
        }
        _actionCaptureDelay = FMath::Max(0.0F,_actionCaptureDelay)+deltaSeconds;
        if (_actionCaptureDelay<.2F)
        {
            return;
        }
    }
    auto const wait = _stage==0 ? 6.0F : _stage==11 ? .12F : _stage==12 ? .02F : _stage==13 ? .22F : _stage==15 ? .08F : _stage==17 ? .15F : _stage==6 || _stage==8 ? .6F : .8F;
    if (_elapsed<wait)
    {
        return;
    }
    _elapsed = 0;
    FString error;
    if (_stage==0)
    {
        _character = Cast<ATestLevelCharacter>(GetOwner());
        _movement = _character->FindComponentByClass<UWadingMovementComponent>();
        for (TActorIterator<ATimeOfDayController> actor(GetWorld());actor;++actor)
        {
            _controller = *actor;
            break;
        }
        _water = _controller->_weather->GetWaterInteraction();
        _savedEnabled = _movement->IsEnabled();
        _savedWaist = _movement->GetWaistSpeed();
        _savedTransition = _movement->GetTransition();
        _movement->SetTuning(true,.55F,.25F,false);
        auto map = GetWorld()->GetMapName();
        map.RemoveFromStart(GetWorld()->StreamingLevelsPrefix);
        auto const dataPath = TEXT("/Game/Environment/Water/DA_") + map + TEXT(".DA_") + map;
        TObjectPtr<UWaterSurfaceData> const data = LoadObject<UWaterSurfaceData>(nullptr,*dataPath);
        bool found = false;
        FCollisionQueryParams params(SCENE_QUERY_STAT(WadingVerification),true);
        params.AddIgnoredActor(_character);
        for (auto const& triangle : data->_triangles)
        {
            auto const center = (triangle._a+triangle._b+triangle._c)/3;
            FHitResult hit;
            if (GetWorld()->LineTraceSingleByChannel(hit,center+FVector(0,0,300),center-FVector(0,0,1000),ECC_Visibility,params))
            {
                auto const depth = center.Z-hit.ImpactPoint.Z;
                FHitResult overhead;
                auto const roof = GetWorld()->LineTraceSingleByChannel(overhead,center+FVector(0,0,1000),center+FVector(0,0,3),ECC_Visibility,params);
                auto const bodyCenter = center+FVector(0,0,_character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-_movement->GetWaistHeight());
                auto const blocked = GetWorld()->OverlapBlockingTestByChannel(bodyCenter,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(_character->GetCapsuleComponent()->GetScaledCapsuleRadius()+5,_character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),params);
                if (!roof && !blocked && depth>_movement->GetWaistHeight()*1.2F && depth<_movement->GetWaistHeight()*1.8F && hit.ImpactNormal.Z>.9F)
                {
                    // 같은 이동 경로가 깊은 물과 검증 다리 높이에서 모두 열려 있어야 거리를 비교할 수 있다.
                    auto const capsule = FCollisionShape::MakeCapsule(_character->GetCapsuleComponent()->GetScaledCapsuleRadius()+5,_character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
                    auto const dryCenter = center+FVector(0,0,_character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+_movement->GetWaistHeight()*.15F+2);
                    for (int32 index=0;index<16;++index)
                    {
                        auto const angle = 2*PI*index/16;
                        FVector const direction(FMath::Cos(angle),FMath::Sin(angle),0);
                        FVector destination;
                        FVector normal;
                        auto const clear = !GetWorld()->SweepTestByChannel(bodyCenter,bodyCenter+direction*300,FQuat::Identity,ECC_Pawn,capsule,params)
                            && !GetWorld()->SweepTestByChannel(dryCenter,dryCenter+direction*300,FQuat::Identity,ECC_Pawn,capsule,params)
                            && _water->FindSurface(center+direction*250,destination,normal);
                        if (clear)
                        {
                            _surface = center;
                            _travelDirection = direction;
                            found = true;
                            break;
                        }
                    }
                    if (found)
                    {
                        break;
                    }
                }
            }
        }
        Record(found,TEXT("실제 수면과 허리보다 깊은 지형 지점 검색"));
        if (!found)
        {
            FPlatformMisc::RequestExitWithStatus(false,1);
            return;
        }
        _platform = GetWorld()->SpawnActor<AActor>();
        _floor = NewObject<UBoxComponent>(_platform);
        _platform->SetRootComponent(_floor);
        _floor->SetBoxExtent(FVector(400,400,5));
        _floor->SetCollisionProfileName(TEXT("BlockAll"));
        _floor->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
        _floor->SetHiddenInGame(true);
        _floor->RegisterComponent();
        auto camera = _character->GetCameraDefaults();
        camera[TEXT("Zoom")] = -.6F;
        camera[TEXT("OffsetX")] = -500;
        camera[TEXT("OffsetY")] = -500;
        camera[TEXT("OffsetZ")] = 700;
        camera[TEXT("CollisionEnabled")] = 0;
        camera[TEXT("Pitch")] = 50;
        camera[TEXT("Fov")] = 45;
        camera[TEXT("TrackHorizontal")] = 0;
        camera[TEXT("TrackVertical")] = 0;
        _character->ApplyCameraSettings(camera,error);
        _character->FindComponentByClass<UScreenshotModeComponent>()->SetScreenshotActive(true);
        _controller->GetClock()->SetHour(14);
        _controller->GetClock()->SetPaused(true);
        auto settings = _controller->GetSettings();
        settings[TEXT("WeatherMode")] = 0;
        settings[TEXT("WaterEnabled")] = 1;
        settings[TEXT("WaterCharacter")] = 1;
        _controller->ApplySettings(settings,error);
        _character->SetActorRotation(_travelDirection.Rotation());
        Place(.1F);
        _jumpVelocity = FMath::Sqrt(2.0F*FMath::Abs(_character->GetCharacterMovement()->GetGravityZ())*230.0F*_character->GetMesh()->GetComponentScale().GetAbsMax());
    }
    else if (_stage>=1 && _stage<=4)
    {
        float const expected[]{1,.9F,.75F,.55F};
        Record(FMath::IsNearlyEqual(_movement->GetSpeedScale(),expected[_stage-1],.035F),FString::Printf(TEXT("깊이 단계 %d의 속도 비율 %.2f"),_stage,_movement->GetSpeedScale()));
        if (_stage<4)
        {
            float const ratios[]{.1F,.3F,.55F,1};
            Place(ratios[_stage]);
        }
        else
        {
            Capture(TEXT("WaistWading"));
            auto settings = _controller->GetSettings();
            settings[TEXT("WaterEnabled")] = 0;
            _controller->ApplySettings(settings,error);
        }
    }
    else if (_stage==5)
    {
        Record(_movement->IsSubmerged() && _movement->GetSpeedScale()<.6F,TEXT("수면 시각 효과를 꺼도 감속 유지"));
        auto settings = _controller->GetSettings();
        settings[TEXT("WaterEnabled")] = 1;
        _controller->ApplySettings(settings,error);
        Place(1);
    }
    else if (_stage==6)
    {
        _waterDistance = float(FVector::Dist2D(_start,_character->GetActorLocation()));
        Record(_waterDistance>10,TEXT("허리 깊이에서도 실제 이동 가능"));
        Record(_water->GetEmissionCount(7)>0,TEXT("깊은 물 이동에서 낮은 몸 물결 생성"));
        Place(-.15F);
    }
    else if (_stage==7)
    {
        Record(!_movement->IsSubmerged() && FMath::IsNearlyEqual(_movement->GetSpeedScale(),1,.01F),TEXT("물 위 다리 높이에서 감속 해제"));
        _start = _character->GetActorLocation();
    }
    else if (_stage==8)
    {
        _dryDistance = float(FVector::Dist2D(_start,_character->GetActorLocation()));
        Record(_dryDistance>_waterDistance*1.25F,TEXT("같은 시간 실제 이동 거리가 육지보다 짧음"));
        Place(1);
    }
    else if (_stage==9)
    {
        _movement->SetTuning(false,.55F,.25F,false);
    }
    else if (_stage==10)
    {
        Record(FMath::IsNearlyEqual(_movement->GetSpeedScale(),1),TEXT("별도 이동 규칙 토글로 감속 해제"));
        _movement->SetTuning(true,.55F,.25F,false);
        _before = _water->GetEmissionCount(3);
        _landing = _water->GetEmissionCount(4);
        UE_LOG(LogTemp,Display,TEXT("도약 전: 접촉=%d 지상=%d 점프가능=%d 위치=%s 수면=%s"),_water->IsWet(),_character->GetCharacterMovement()->IsMovingOnGround(),_character->CanJump(),*_character->GetActorLocation().ToString(),*_surface.ToString());
        _character->RequestJump();
    }
    else if (_stage==11)
    {
        UE_LOG(LogTemp,Display,TEXT("도약 후: 접촉=%d 공중=%d 속도=%s 위치=%s"),_water->IsWet(),_character->GetCharacterMovement()->IsFalling(),*_character->GetVelocity().ToString(),*_character->GetActorLocation().ToString());
        Record(_water->GetEmissionCount(3)==_before+1,TEXT("실제 도약에서 한 번 물튀김"));
        Record(FMath::IsNearlyEqual(_character->GetCharacterMovement()->JumpZVelocity,_jumpVelocity,.1F),TEXT("수중에서도 점프 높이 설정 유지"));
        _character->StopJumping();
        Capture(TEXT("Jump"));
    }
    else if (_stage==12)
    {
        Record(_water->GetEmissionCount(4)==_landing+1,TEXT("수면 재진입에서 착지 반응 한 번"));
    }
    else if (_stage==13)
    {
        Capture(TEXT("Landing"));
    }
    else if (_stage==14)
    {
        Record(_water->GetEmissionCount(4)==_landing+1,TEXT("바닥 착지에서 수면 재진입 효과 중복 없음"));
        Place(1);
        _before = _water->GetEmissionCount(6);
        _notifies = _water->GetActionNotifyCount();
        Record(_character->RequestAttack(),TEXT("허리 깊이에서 공격 실행"));
    }
    else if (_stage==15)
    {
        Record(_water->GetActionNotifyCount()>_notifies && _water->GetEmissionCount(6)==_before+1,TEXT("공격 알림에 맞춘 효과 한 번"));
        bool large = false;
        for (auto const& sample : _water->GetActionSamples())
        {
            large |= sample._kind==6 && sample._radius>70 && sample._droplets>=10;
        }
        Record(large,TEXT("허리 깊이 공격에서도 넓은 반경과 충분한 물방울 유지"));
        Capture(TEXT("Attack"));
    }
    else if (_stage==16)
    {
        Place(1);
        _before = _water->GetEmissionCount(5);
        Record(_character->RequestDodge(_travelDirection,true),TEXT("허리 깊이에서 회피 실행"));
    }
    else if (_stage==17)
    {
        Record(_water->GetEmissionCount(5)>_before,TEXT("회피 이동 방향의 수면 반응"));
        Capture(TEXT("Dodge"));
    }
    else if (_stage==18)
    {
        Record(_water->GetEmissionCount(5)<=_before+4,TEXT("회피 물길 횟수 상한 4회"));
        Place(-.15F);
        _before = _water->GetEmissionCount(6);
        _character->RequestAttack();
    }
    else if (_stage==19)
    {
        Record(_water->GetEmissionCount(6)==_before,TEXT("물 위 다리에서 공격 물튀김 제외"));
        auto const file = FPaths::ProjectSavedDir()/TEXT("WadingVerification/PreviousV5.json");
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(file),true);
        auto values = _controller->GetSettings();
        Record(_controller->SavePreset(file,values,error),TEXT("새 수면 설정 버전 6 저장"));
        FString json;
        FFileHelper::LoadFileToString(json,*file);
        TSharedPtr<FJsonObject> root;
        FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json),root);
        root->SetNumberField(TEXT("version"),5);
        for (FString const key : {TEXT("WaterJumpStrength"),TEXT("WaterAttackStrength"),TEXT("WaterDodgeStrength")})
        {
            root->GetObjectField(TEXT("settings"))->RemoveField(key);
        }
        FJsonSerializer::Serialize(root.ToSharedRef(),TJsonWriterFactory<>::Create(&json));
        FFileHelper::SaveStringToFile(json,*file);
        TMap<FName,float> loaded;
        Record(_controller->LoadPreset(file,loaded,error) && loaded.FindRef(TEXT("WaterAttackStrength"))==1 && loaded.FindRef(TEXT("WaterFootStrength"))==values.FindRef(TEXT("WaterFootStrength")),TEXT("이전 버전 5 보존과 큰 동작 설정 보충"));
        Record(_water->GetActiveDroplets()<=200,TEXT("연속 동작에도 물방울 풀 상한 유지"));
        _character->FindComponentByClass<UCharacterCombatComponent>()->CancelAttack();
        _character->FindComponentByClass<UScreenshotModeComponent>()->SetScreenshotActive(false);
        for (TObjectIterator<UTestLevelHUDWidget> hud;hud;++hud)
        {
            if (hud->GetWorld()==GetWorld() && hud->IsVisible())
            {
                hud->ToggleTODSettings();
            }
        }
    }
    else if (_stage==20)
    {
        bool controls = false;
        for (TObjectIterator<UTimeOfDaySettingsWidget> widget;widget;++widget)
        {
            if (widget->GetWorld()!=GetWorld() || !widget->IsVisible())
            {
                continue;
            }
            widget->Execute(TEXT("WeatherTab"));
            TObjectPtr<UCheckBox> const enabled = Cast<UCheckBox>(widget->WidgetTree->FindWidget(TEXT("WadingEnabled")));
            TObjectPtr<USpinBox> const waist = Cast<USpinBox>(widget->WidgetTree->FindWidget(TEXT("WadingWaistSpeed")));
            TObjectPtr<UExpandableArea> const group = Cast<UExpandableArea>(widget->WidgetTree->FindWidget(TEXT("WadingGroup")));
            controls = IsValid(enabled) && IsValid(waist) && IsValid(group) && IsValid(widget->WidgetTree->FindWidget(TEXT("WaterAttackStrengthNumber")));
            if (controls)
            {
                waist->SetValue(65);
                enabled->SetIsChecked(false);
                enabled->OnCheckStateChanged.Broadcast(false);
                Record(!_movement->IsEnabled() && FMath::IsNearlyEqual(_movement->GetWaistSpeed(),.65F),TEXT("수중 이동 UI에서 별도 규칙 수치·토글 편집"));
                enabled->SetIsChecked(true);
                enabled->OnCheckStateChanged.Broadcast(true);
                widget->Execute(TEXT("Default"));
                Record(_movement->IsEnabled() && FMath::IsNearlyEqual(_movement->GetWaistSpeed(),.65F),TEXT("환경 A 비교가 별도 이동 규칙을 초기화하지 않음"));
                waist->SetValue(55);
                group->SetIsExpanded(true);
                widget->WidgetTree->ForEachWidget([](TObjectPtr<UWidget> const item)
                {
                    if (TObjectPtr<UScrollBox> const scroll = Cast<UScrollBox>(item);IsValid(scroll))
                    {
                        scroll->ScrollToEnd();
                    }
                });
            }
        }
        Record(controls,TEXT("기존 날씨 패널에 동작별 물튀김과 별도 이동 테스트 UI 연결"));
    }
    else if (_stage==21)
    {
        Capture(TEXT("Settings"));
    }
    else if (_stage==22)
    {
        Finish();
        return;
    }
    ++_stage;
#endif
}

