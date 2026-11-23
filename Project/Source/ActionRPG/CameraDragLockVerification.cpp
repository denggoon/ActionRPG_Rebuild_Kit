#include "CameraSettingsWidget.h"
#include "TestLevelHUDWidget.h"
#include "TestLevelCharacter.h"
#include "CameraSettingsPreset.h"
#include "CharacterTargetingComponent.h"
#include "TrainingDummyActor.h"
#include "TargetableComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CheckBox.h"
#include "Components/Button.h"
#include "Components/ExpandableArea.h"
#include "Components/ScrollBox.h"
#include "Components/SpinBox.h"
#include "EngineUtils.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/HittestGrid.h"
#include "Layout/WidgetPath.h"
#include "Widgets/SWindow.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Slate/SceneViewport.h"
#include "UnrealClient.h"

bool UCameraSettingsWidget::VerifyDragLocks()
{
#if !UE_BUILD_SHIPPING
    auto const character=GetCharacter();
    if (!IsValid(character) || !_namedPresetsReady)
    {
        return false;
    }
    auto const initial=character->CaptureCameraSettings();
    auto const location=character->GetActorLocation();
    auto const rotation=character->GetActorRotation();
    auto const directory=FPaths::ProjectSavedDir()/TEXT("CameraDragLockVerification");
    IFileManager::Get().MakeDirectory(*directory,true);
    bool passed=true;
    TArray<TSharedPtr<FJsonValue>> checks;
    auto const record=[&](bool const success,FString const& label)
    {
        passed&=success;
        auto const entry=MakeShared<FJsonObject>();
        entry->SetBoolField(TEXT("passed"),success);
        entry->SetStringField(TEXT("label"),label);
        checks.Add(MakeShared<FJsonValueObject>(entry));
    };
    FString error;
    record(initial[TEXT("DragYawLock")]==0 && initial[TEXT("DragPitchLock")]==0,TEXT("첨부 설정 시작 기본값은 양축 자유"));
    record(character->GetLegacyCameraDefaults()[TEXT("DragYawLock")]==0 && character->GetLegacyCameraDefaults()[TEXT("DragPitchLock")]==0,TEXT("기존 탐험 기본값은 양축 자유"));
    for (int32 mask=0;mask<4;++mask)
    {
        character->SetCameraSetting(TEXT("AutoAngle"),0);
        character->SetCameraSetting(TEXT("Orbit"),30);
        character->SetCameraSetting(TEXT("Pitch"),45);
        character->SetCameraSetting(TEXT("DragYawLock"),mask&1 ? 1 : 0);
        character->SetCameraSetting(TEXT("DragPitchLock"),mask&2 ? 1 : 0);
        record(character->GetCameraSetting(TEXT("Orbit"))==30 && character->GetCameraSetting(TEXT("Pitch"))==45,TEXT("잠금 전환 시 현재 각도 유지"));
        character->RotateCamera(2,3);
        record(FMath::IsNearlyEqual(character->GetCameraSetting(TEXT("Orbit")),30+(mask&1 ? 0 : 2*character->GetCameraSetting(TEXT("OrbitSensitivity")))),FString::Printf(TEXT("일반 상태 조합%d 좌우 입력"),mask));
        record(FMath::IsNearlyEqual(character->GetCameraSetting(TEXT("Pitch")),45-(mask&2 ? 0 : 3*character->GetCameraSetting(TEXT("PitchSensitivity")))),FString::Printf(TEXT("일반 상태 조합%d 상하 입력"),mask));
    }
    TObjectPtr<UCharacterTargetingComponent> const targeting=character->FindComponentByClass<UCharacterTargetingComponent>();
    bool selected=false;
    for (TActorIterator<ATrainingDummyActor> actor(character->GetWorld());actor;++actor)
    {
        TObjectPtr<UTargetableComponent> const target=actor->FindComponentByClass<UTargetableComponent>();
        character->SetActorLocation(actor->GetActorLocation()+FVector(-200,0,100));
        if (IsValid(target) && targeting->Select(*target))
        {
            selected=true;
            break;
        }
    }
    record(selected,TEXT("실제 훈련 대상 주목 준비"));
    if (selected)
    {
        for (int32 mask=0;mask<4;++mask)
        {
            character->SetCameraSetting(TEXT("LockOrbit"),0);
            character->SetCameraSetting(TEXT("LockPitch"),35);
            character->SetCameraSetting(TEXT("DragYawLock"),mask&1 ? 1 : 0);
            character->SetCameraSetting(TEXT("DragPitchLock"),mask&2 ? 1 : 0);
            character->RotateCamera(2,3);
            record(FMath::IsNearlyEqual(character->GetCameraSetting(TEXT("LockOrbit")),mask&1 ? 0 : 2*character->GetCameraSetting(TEXT("OrbitSensitivity"))) && FMath::IsNearlyEqual(character->GetCameraSetting(TEXT("LockPitch")),35-(mask&2 ? 0 : 3*character->GetCameraSetting(TEXT("PitchSensitivity")))),FString::Printf(TEXT("주목 상태 조합%d 축 잠금"),mask));
        }
    }
    targeting->Release();
    character->SetActorLocation(location);
    character->SetActorRotation(rotation);
    auto automatic=initial;
    automatic[TEXT("AutoAngle")]=1;
    automatic[TEXT("AngleStart")]=30;
    automatic[TEXT("AngleEnd")]=80;
    automatic[TEXT("AngleTarget")]=10;
    automatic[TEXT("Pitch")]=45;
    automatic[TEXT("Zoom")]=0;
    automatic[TEXT("DragYawLock")]=1;
    automatic[TEXT("DragPitchLock")]=1;
    character->ApplyCameraSettings(automatic,error);
    FMinimalViewInfo beforeZoom;
    character->CalcCamera(10,beforeZoom);
    character->SetCameraStateForVerification(.8F,automatic[TEXT("Orbit")],45);
    character->RotateCamera(10,10);
    FMinimalViewInfo afterZoom;
    character->CalcCamera(10,afterZoom);
    record(FMath::IsNearlyEqual(-afterZoom.Rotation.Pitch,10,.05),TEXT("차단된 드래그는 줌 자동 각도 연출을 중단하지 않음"));
    record(!FMath::IsNearlyEqual(FVector::Distance(beforeZoom.Location,character->GetActorLocation()),FVector::Distance(afterZoom.Location,character->GetActorLocation()),1),TEXT("양축 잠금에서도 줌 거리 변경 허용"));
    character->ApplyCameraSettings(initial,error);
    SelectDefault();
    EditSetting(TEXT("DragPitchLock"),1);
    record(!IsViewingDefaults() && character->GetCameraSetting(TEXT("DragPitchLock"))==1,TEXT("A에서 잠금 편집 시 B 전환"));
    SelectDefault();
    record(character->GetCameraSetting(TEXT("DragPitchLock"))==0,TEXT("A 비교 시 첨부 설정의 상하 자유 복원"));
    SelectCandidate();
    record(character->GetCameraSetting(TEXT("DragPitchLock"))==1,TEXT("B 비교 시 잠근 작업값 보존"));
    EditSetting(TEXT("DragYawLock"),1);
    record(CommitNamedPreset(TEXT("Save"),TEXT("축 고정 검사"),error),TEXT("축 잠금을 사용자 프리셋으로 저장"));
    auto users=FCameraNamedPresets::BuiltIns(character->GetCameraDefaults(),character->GetLegacyCameraDefaults());
    record(FCameraNamedPresets::Load(_presetPath,users,error) && users.Last()._values[TEXT("DragYawLock")]==1 && users.Last()._values[TEXT("DragPitchLock")]==1,TEXT("사용자 목록 버전8 잠금 복원"));
    FString oldLibrary;
    FFileHelper::LoadFileToString(oldLibrary,*_presetPath);
    TSharedPtr<FJsonObject> library;
    FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(oldLibrary),library);
    library->SetNumberField(TEXT("settingsVersion"),7);
    for (auto const& entry : library->GetArrayField(TEXT("presets")))
    {
        entry->AsObject()->GetObjectField(TEXT("settings"))->RemoveField(TEXT("OcclusionDisplay"));
        entry->AsObject()->GetObjectField(TEXT("settings"))->RemoveField(TEXT("DragYawLock"));
        entry->AsObject()->GetObjectField(TEXT("settings"))->RemoveField(TEXT("DragPitchLock"));
    }
    FJsonSerializer::Serialize(library.ToSharedRef(),TJsonWriterFactory<>::Create(&oldLibrary));
    auto const oldPath=directory/TEXT("LegacyLibrary.json");
    FFileHelper::SaveStringToFile(oldLibrary,*oldPath);
    record(FCameraNamedPresets::Load(oldPath,users,error) && users.Last()._values[TEXT("DragYawLock")]==0 && users.Last()._values[TEXT("DragPitchLock")]==0,TEXT("이전 버전7 사용자 프리셋은 양축 해제로 보충"));
    auto const path=directory/TEXT("Axis.json");
    record(ExportSettings(path,error),TEXT("축 잠금 단일 설정 내보내기"));
    TMap<FName,float> loaded;
    record(FCameraSettingsPreset::Load(path,loaded,error) && loaded[TEXT("DragYawLock")]==1 && loaded[TEXT("DragPitchLock")]==1,TEXT("현재 버전 단일 설정 잠금 복원"));
    FString json;
    FFileHelper::LoadFileToString(json,*path);
    TSharedPtr<FJsonObject> previous;
    FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json),previous);
    previous->SetNumberField(TEXT("version"),7);
    previous->GetObjectField(TEXT("settings"))->RemoveField(TEXT("OcclusionDisplay"));
    previous->GetObjectField(TEXT("settings"))->RemoveField(TEXT("DragYawLock"));
    previous->GetObjectField(TEXT("settings"))->RemoveField(TEXT("DragPitchLock"));
    FJsonSerializer::Serialize(previous.ToSharedRef(),TJsonWriterFactory<>::Create(&json));
    FFileHelper::SaveStringToFile(json,*path);
    record(FCameraSettingsPreset::Load(path,loaded,error) && loaded[TEXT("DragYawLock")]==0 && loaded[TEXT("DragPitchLock")]==0 && loaded[TEXT("Pitch")]==initial[TEXT("Pitch")],TEXT("이전 버전7 파일은 양축 해제로 보충하고 구도 보존"));
    loaded[TEXT("DragYawLock")]=.5F;
    record(!FCameraSettingsPreset::Validate(loaded,error),TEXT("축 잠금의 잘못된 중간값 거부"));
    Reset();
    record(character->GetCameraSetting(TEXT("DragPitchLock"))==0,TEXT("기본값 복원은 첨부 설정의 상하 자유"));
    Undo();
    record(character->GetCameraSetting(TEXT("DragYawLock"))==1 && character->GetCameraSetting(TEXT("DragPitchLock"))==1,TEXT("되돌리기로 복원 직전 축 상태 복구"));
    character->ApplyCameraSettings(initial,error);
    _candidate=initial;
    _selectedPreset=0;
    _viewingDefaults=false;
    RefreshValues();
    auto const result=MakeShared<FJsonObject>();
    result->SetBoolField(TEXT("passed"),passed);
    result->SetArrayField(TEXT("checks"),checks);
    FJsonSerializer::Serialize(result,TJsonWriterFactory<>::Create(&json));
    FFileHelper::SaveStringToFile(json,*(directory/TEXT("unit.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    return passed;
#else
    return false;
#endif
}

void UTestLevelHUDWidget::VerifyCameraDragLocks(float const deltaSeconds)
{
#if !UE_BUILD_SHIPPING
    _dragCheckTime+=deltaSeconds;
    if (_dragCheckTime<(_dragCheckStep==0 ? 5.0F : 1.0F) || !IsValid(_cameraSettings))
    {
        return;
    }
    _dragCheckTime=0;
    auto const directory=FPaths::ProjectSavedDir()/TEXT("CameraDragLockVerification");
    auto const character=CastChecked<ATestLevelCharacter>(GetOwningPlayerPawn());
    auto const record=[&](bool const passed,FString const& label)
    {
        _dragCheckPassed&=passed;
        auto const entry=MakeShared<FJsonObject>();
        entry->SetBoolField(TEXT("passed"),passed);
        entry->SetStringField(TEXT("label"),label);
        _dragChecks.Add(MakeShared<FJsonValueObject>(entry));
    };
    auto const checkbox=[&](FName const id,bool const touch)
    {
        TObjectPtr<UCheckBox> const toggle=CastChecked<UCheckBox>(_cameraSettings->WidgetTree->FindWidget(id));
        auto& app=FSlateApplication::Get();
        auto const widget=toggle->TakeWidget();
        auto const window=app.FindWidgetWindow(widget);
        auto const position=toggle->GetCachedGeometry().LocalToAbsolute(toggle->GetCachedGeometry().GetLocalSize()*.5);
        auto widgets=window->GetHittestGrid().GetBubblePath(position,0,false);
        FWidgetPath const path(widgets);
        record(path.ContainsWidget(&widget.Get()),TEXT("체크박스 실제 화면 입력 경로 확인"));
        auto const down=touch ? FPointerEvent(INPUTDEVICEID_NONE,0,position,position,1.0F,true,false,false,FModifierKeysState(),TOptional<int32>(0)) : FPointerEvent(0,position,position,TSet<FKey>{EKeys::LeftMouseButton},EKeys::LeftMouseButton,0,FModifierKeysState());
        auto const up=touch ? FPointerEvent(INPUTDEVICEID_NONE,0,position,position,0.0F,false,false,false,FModifierKeysState(),TOptional<int32>(0)) : FPointerEvent(0,position,position,TSet<FKey>{},EKeys::LeftMouseButton,0,FModifierKeysState());
        if (path.IsValid())
        {
            app.RoutePointerDownEvent(path,down);
            app.RoutePointerUpEvent(path,up);
        }
    };
    if (_dragCheckStep==0)
    {
        _dragCheckPassed=_cameraSettings->VerifyDragLocks();
        ToggleCameraSettings();
        // 시작 기본값과 별개로 잠금 해제 클릭 검사를 위한 상태를 준비한다.
        _cameraSettings->EditSetting(TEXT("DragPitchLock"),1);
        _cameraSettings->WidgetTree->ForEachWidget([](auto const widget)
        {
            TObjectPtr<UExpandableArea> const area=Cast<UExpandableArea>(widget);
            if (IsValid(area))
            {
                area->SetIsExpanded(area->GetFName()==TEXT("DragYawLockSection"));
            }
        });
        CastChecked<UScrollBox>(_cameraSettings->WidgetTree->FindWidget(TEXT("SettingsScroll")))->ScrollToStart();
    }
    else if (_dragCheckStep==1)
    {
        FScreenshotRequest::RequestScreenshot(directory/TEXT("Landscape.png"),true,false);
        record(!CastChecked<USpinBox>(_cameraSettings->WidgetTree->FindWidget(TEXT("PitchSensitivityNumber")))->GetIsEnabled(),TEXT("상하 잠금에서 감도 비활성화"));
    }
    else if (_dragCheckStep==2)
    {
        checkbox(TEXT("DragPitchLockToggle"),false);
        record(character->GetCameraSetting(TEXT("DragPitchLock"))==0,TEXT("실제 클릭으로 상하 잠금 해제"));
        checkbox(TEXT("DragYawLockToggle"),false);
        record(character->GetCameraSetting(TEXT("DragYawLock"))==1,TEXT("실제 클릭으로 좌우 잠금 설정"));
        record(CastChecked<USpinBox>(_cameraSettings->WidgetTree->FindWidget(TEXT("PitchSensitivityNumber")))->GetIsEnabled() && !CastChecked<USpinBox>(_cameraSettings->WidgetTree->FindWidget(TEXT("OrbitSensitivityNumber")))->GetIsEnabled(),TEXT("허용한 축만 감도 편집 가능"));
        ApplyDisplayMode(true,false);
        GEngine->GameViewport->GetGameViewport()->SetViewportSize(900,1600);
    }
    else if (_dragCheckStep==3)
    {
        checkbox(TEXT("DragPitchLockToggle"),true);
        record(character->GetCameraSetting(TEXT("DragPitchLock"))==1,TEXT("세로 실제 터치로 상하 잠금 설정"));
        _cameraSettings->SelectDefault();
    }
    else if (_dragCheckStep==4)
    {
        FScreenshotRequest::RequestScreenshot(directory/TEXT("Portrait.png"),true,false);
    }
    else if (_dragCheckStep==5)
    {
        ToggleCameraSettings();
        _dragCheckPosition=character->GetActorLocation();
        FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::W,FModifierKeysState(),0,false,0,0));
    }
    else if (_dragCheckStep==6)
    {
        FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(EKeys::W,FModifierKeysState(),0,false,0,0));
        record(FVector::Dist2D(_dragCheckPosition,character->GetActorLocation())>5,TEXT("패널 종료 후 클릭 없이 이동 복귀"));
        auto const result=MakeShared<FJsonObject>();
        result->SetBoolField(TEXT("passed"),_dragCheckPassed);
        result->SetArrayField(TEXT("checks"),_dragChecks);
        FString json;
        FJsonSerializer::Serialize(result,TJsonWriterFactory<>::Create(&json));
        FFileHelper::SaveStringToFile(json,*(directory/TEXT("results.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FPlatformMisc::RequestExitWithStatus(false,_dragCheckPassed ? 0 : 1);
    }
    ++_dragCheckStep;
#endif
}
