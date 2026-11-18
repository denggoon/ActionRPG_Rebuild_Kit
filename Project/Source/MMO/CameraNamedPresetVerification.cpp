#include "CameraSettingsWidget.h"
#include "CameraSettingsPreset.h"
#include "TestLevelCharacter.h"
#include "TestLevelHUDWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/SpinBox.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SViewport.h"
#include "Input/Events.h"
#include "Serialization/JsonReader.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

bool UCameraSettingsWidget::VerifyNamedPresets()
{
#if !UE_BUILD_SHIPPING
    auto const character = GetCharacter();
    if (!_namedPresetsReady || !IsValid(character))
    {
        return false;
    }
    auto const original = character->CaptureCameraSettings();
    FString error;
    bool passed = true;
    TArray<TSharedPtr<FJsonValue>> checks;
    auto const record = [&](bool const success,FString const& label)
    {
        passed &= success;
        auto const entry = MakeShared<FJsonObject>();
        entry->SetBoolField(TEXT("passed"),success);
        entry->SetStringField(TEXT("label"),label);
        checks.Add(MakeShared<FJsonValueObject>(entry));
    };
    auto const press = [&](FName const name)
    {
        CastChecked<UButton>(WidgetTree->FindWidget(name))->OnClicked.Broadcast();
    };
    constexpr int32 builtInCount = 10;
    constexpr int32 userIndex = builtInCount;
    TMap<FName,float> expected;
    auto const sourceLoaded=FCameraSettingsPreset::Load(FPaths::ProjectSavedDir()/TEXT("CameraPresetVerification/Expected.json"),expected,error);
    expected.Add(TEXT("CollisionEnabled"),0);
    expected.Add(TEXT("OcclusionDisplay"),4);
    expected.Add(TEXT("OcclusionFade"),0);
    expected.Add(TEXT("OcclusionMode"),0);
    expected.Add(TEXT("OcclusionSilhouette"),1);
    record(sourceLoaded && original.OrderIndependentCompareEqual(expected) && original.OrderIndependentCompareEqual(character->GetCameraDefaults()),TEXT("충돌 옵션 OFF와 실루엣 기본값을 반영하고 나머지 구도 보존"));
    record(_namedPresets[1]._values.OrderIndependentCompareEqual(character->GetLegacyCameraDefaults()),TEXT("기존 시작 구도를 별도 탐험 프리셋으로 보존"));
    record(_namedPresets.Num()==builtInCount && _presetChoice->GetOptionCount()==builtInCount,TEXT("기본 제공 프리셋 열 개와 목록 연결"));
    record(_namedPresets.FilterByPredicate([](FCameraNamedPreset const& preset)
    {
        return preset._values.FindRef(TEXT("CollisionEnabled"))==0 && preset._draft.FindRef(TEXT("CollisionEnabled"))==0;
    }).Num()==builtInCount,TEXT("모든 기본 제공 프리셋의 저장값·작업값에서 내부 진입 방지 OFF"));
    TArray<float> const pitches{35,25,20,55,45,75,45};
    TArray<float> const fovs{55,60,65,55,70,45,60};
    TArray<float> const distances{1000,750,1100,1700,1900,1800,1400};
    for (int32 index=3;index<builtInCount;++index)
    {
        auto const& preset = _namedPresets[index];
        auto const sample = index-3;
        record(FCameraSettingsPreset::Validate(preset._values,error)
            && FCameraNamedPresets::ValidateName(preset._name,_namedPresets,index,error)
            && SelectNamedPreset(index,error)
            && character->GetCameraSetting(TEXT("Pitch"))==pitches[sample]
            && character->GetCameraSetting(TEXT("Fov"))==fovs[sample]
            && character->GetCameraSetting(TEXT("Projection"))==(index==9 ? 1 : 0),preset._name+TEXT(" · 목록 선택과 수치 유효성"));
        auto const offset = FVector(character->GetCameraSetting(TEXT("OffsetX")),character->GetCameraSetting(TEXT("OffsetY")),character->GetCameraSetting(TEXT("OffsetZ")));
        record(FMath::IsNearlyEqual(offset.Size(),distances[sample],.1)
            && character->GetCameraSetting(TEXT("Zoom"))==0
            && character->GetCameraSetting(TEXT("CollisionEnabled"))==original[TEXT("CollisionEnabled")]
            && character->GetCameraSetting(TEXT("OcclusionSilhouette"))==original[TEXT("OcclusionSilhouette")]
            && character->GetCameraSetting(TEXT("ScrollSensitivity"))==original[TEXT("ScrollSensitivity")],preset._name+TEXT(" · 시작 거리와 공통 가림·입력 설정"));
        FMinimalViewInfo sampleView;
        character->CalcCamera(0,sampleView);
        record(FMath::IsNearlyEqual(-sampleView.Rotation.Pitch,pitches[sample],.05)
            && sampleView.ProjectionMode==(index==9 ? ECameraProjectionMode::Orthographic : ECameraProjectionMode::Perspective),preset._name+TEXT(" · 실제 카메라 각도와 투영"));
    }
    SelectNamedPreset(0,error);
    record(SelectNamedPreset(2,error) && character->GetCameraSetting(TEXT("Zoom"))==-1 && character->GetCameraSetting(TEXT("Pitch"))==60 && character->GetCameraSetting(TEXT("Fov"))==38 && character->GetCameraSetting(TEXT("CollisionEnabled"))==0,TEXT("참고 영상 구도·내부 진입 방지 미사용 적용"));
    FMinimalViewInfo view;
    character->CalcCamera(0,view);
    record(FMath::IsNearlyEqual(-view.Rotation.Pitch,60,.05) && FMath::IsNearlyEqual(FVector::Distance(view.Location,character->GetActorLocation()),FVector(700,700,1200).Size()*character->GetCameraSetting(TEXT("ZoomOutScale")),1),TEXT("실제 카메라 각도와 거리 반영"));
    auto const widthAt = [&]()
    {
        FMinimalViewInfo sample;
        character->CalcCamera(0,sample);
        return sample.OrthoWidth;
    };
    auto const choice = CastChecked<UCameraChoiceBox>(WidgetTree->FindWidget(TEXT("ProjectionChoice")));
    choice->OnSelectionChanged.Broadcast(choice->GetOptionAtIndex(1),ESelectInfo::OnMouseClick);
    character->CalcCamera(0,view);
    record(view.ProjectionMode==ECameraProjectionMode::Orthographic,TEXT("투영 선택 UI가 실제 카메라에 직교 투영 적용"));
    record(!WidgetTree->FindWidget(TEXT("FovNumber"))->GetIsEnabled() && WidgetTree->FindWidget(TEXT("OrthoWidthNumber"))->GetIsEnabled(),TEXT("투영 방식별 시야각·직교 폭 편집 가능 상태"));
    auto const initialWidth = widthAt();
    EditSetting(TEXT("OrthoWidth"),3800);
    record(FMath::IsNearlyEqual(widthAt(),initialWidth*2,.1),TEXT("직교 폭 배율이 실제 화면 범위에 반영"));
    EditSetting(TEXT("Zoom"),0);
    character->ApplyCameraSettings(character->CaptureCameraSettings(),error);
    record(FMath::IsNearlyEqual(initialWidth*2/widthAt(),character->GetCameraSetting(TEXT("ZoomOutScale")),.001),TEXT("직교 투영의 줌 설정과 최대 줌아웃 범위 유지"));
    auto const projectionPath = FPaths::GetPath(_presetPath)/TEXT("Projection.json");
    TMap<FName,float> projectionLoaded;
    record(ExportSettings(projectionPath,error) && FCameraSettingsPreset::Load(projectionPath,projectionLoaded,error) && projectionLoaded[TEXT("Projection")]==1 && projectionLoaded[TEXT("OrthoWidth")]==3800,TEXT("버전 7 단일 설정에서 투영 방식·직교 폭 복원"));
    FString projectionJson;
    FFileHelper::LoadFileToString(projectionJson,*projectionPath);
    TSharedPtr<FJsonObject> previous;
    FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(projectionJson),previous);
    if (previous.IsValid())
    {
        previous->SetNumberField(TEXT("version"),6);
        previous->GetObjectField(TEXT("settings"))->RemoveField(TEXT("OcclusionDisplay"));
        previous->GetObjectField(TEXT("settings"))->RemoveField(TEXT("DragYawLock"));
        previous->GetObjectField(TEXT("settings"))->RemoveField(TEXT("DragPitchLock"));
        previous->GetObjectField(TEXT("settings"))->RemoveField(TEXT("Projection"));
        previous->GetObjectField(TEXT("settings"))->RemoveField(TEXT("OrthoWidth"));
        FJsonSerializer::Serialize(previous.ToSharedRef(),TJsonWriterFactory<>::Create(&projectionJson));
        FFileHelper::SaveStringToFile(projectionJson,*projectionPath);
        record(FCameraSettingsPreset::Load(projectionPath,projectionLoaded,error) && projectionLoaded[TEXT("Projection")]==0 && projectionLoaded[TEXT("OrthoWidth")]==1900 && projectionLoaded[TEXT("Pitch")]==60,TEXT("이전 버전 6 설정은 원근 투영을 보충하고 기존 구도 보존"));
    }
    character->ApplyCameraSettings(original,error);
    _candidate = original;
    RefreshValues();
    record(!CommitNamedPreset(TEXT("Overwrite"),TEXT(""),error),TEXT("기본 제공 프리셋 덮어쓰기 차단"));
    record(!CommitNamedPreset(TEXT("Delete"),TEXT(""),error),TEXT("기본 제공 프리셋 삭제 차단"));
    EditSetting(TEXT("Fov"),42);
    press(TEXT("SaveCameraPreset"));
    record(_presetPopup->GetVisibility()==ESlateVisibility::Visible,TEXT("새로 저장 버튼이 이름 입력 팝업 표시"));
    _presetName->SetText(FText::FromString(TEXT("들판 카메라")));
    press(TEXT("CameraPresetAccept"));
    record(_presetChoice->GetOptionCount()==builtInCount+1 && _selectedPreset==userIndex && _presetChoice->GetSelectedOption()==TEXT("들판 카메라"),TEXT("이름 입력 확인 후 목록 추가·선택"));
    record(_namedPresets[userIndex]._values[TEXT("Fov")]==42,TEXT("보이는 수치를 새 프리셋으로 저장"));
    record(!CommitNamedPreset(TEXT("Save"),TEXT("들판 카메라"),error) && _namedPresets.Num()==builtInCount+1,TEXT("중복 이름 거부 및 목록 보존"));
    record(!CommitNamedPreset(TEXT("Save"),TEXT("참고 영상 · 높은 사선"),error),TEXT("기본 제공 이름과의 중복 거부"));
    record(!CommitNamedPreset(TEXT("Save"),TEXT(""),error) && !CommitNamedPreset(TEXT("Save"),FString::ChrN(41,TEXT('가')),error),TEXT("빈 이름·40자 초과 거부"));
    record(!CommitNamedPreset(TEXT("Rename"),TEXT("줄\n바꿈"),error),TEXT("이름 제어 문자 거부"));
    EditSetting(TEXT("Fov"),45);
    SelectNamedPreset(1,error);
    SelectNamedPreset(userIndex,error);
    record(character->GetCameraSetting(TEXT("Fov"))==45 && _namedPresets[userIndex]._values[TEXT("Fov")]==42,TEXT("프리셋 전환 후 미확정 작업값 복구 및 저장값 유지"));
    SelectDefault();
    record(_viewingDefaults && character->CaptureCameraSettings().OrderIndependentCompareEqual(character->GetCameraDefaults()),TEXT("A는 선택 프리셋과 별개로 패키지 기본값 표시"));
    SelectCandidate();
    record(character->GetCameraSetting(TEXT("Fov"))==45,TEXT("B 복귀 후 사용자 작업값 유지"));
    press(TEXT("OverwriteCameraPreset"));
    press(TEXT("CameraPresetAccept"));
    record(_namedPresets[userIndex]._values[TEXT("Fov")]==45,TEXT("팝업 확인 후 명시적 덮어쓰기"));
    press(TEXT("RenameCameraPreset"));
    _presetName->SetText(FText::FromString(TEXT("전투 사선")));
    press(TEXT("CameraPresetAccept"));
    record(_presetChoice->GetSelectedOption()==TEXT("전투 사선"),TEXT("이름 변경 팝업과 목록 동기화"));
    auto loaded = FCameraNamedPresets::BuiltIns(character->GetCameraDefaults(),character->GetLegacyCameraDefaults());
    record(FCameraNamedPresets::Load(_presetPath,loaded,error) && loaded.Num()==builtInCount+1 && loaded[userIndex]._name==TEXT("전투 사선") && loaded[userIndex]._values[TEXT("Fov")]==45,TEXT("재실행용 파일에서 이름·전체 수치 복원"));
    FString oldLibraryJson;
    FFileHelper::LoadFileToString(oldLibraryJson,*_presetPath);
    TSharedPtr<FJsonObject> oldLibrary;
    FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(oldLibraryJson),oldLibrary);
    if (oldLibrary.IsValid())
    {
        oldLibrary->SetNumberField(TEXT("settingsVersion"),6);
        for (auto const& entry : oldLibrary->GetArrayField(TEXT("presets")))
        {
            entry->AsObject()->GetObjectField(TEXT("settings"))->RemoveField(TEXT("OcclusionDisplay"));
            entry->AsObject()->GetObjectField(TEXT("settings"))->RemoveField(TEXT("DragYawLock"));
            entry->AsObject()->GetObjectField(TEXT("settings"))->RemoveField(TEXT("DragPitchLock"));
            entry->AsObject()->GetObjectField(TEXT("settings"))->RemoveField(TEXT("Projection"));
            entry->AsObject()->GetObjectField(TEXT("settings"))->RemoveField(TEXT("OrthoWidth"));
        }
        FJsonSerializer::Serialize(oldLibrary.ToSharedRef(),TJsonWriterFactory<>::Create(&oldLibraryJson));
        auto const oldPath = FPaths::GetPath(_presetPath)/TEXT("LegacyLibrary.json");
        FFileHelper::SaveStringToFile(oldLibraryJson,*oldPath);
        record(FCameraNamedPresets::Load(oldPath,loaded,error) && loaded[userIndex]._values[TEXT("Projection")]==0 && loaded[userIndex]._values[TEXT("OrthoWidth")]==1900 && loaded[userIndex]._name==TEXT("전투 사선"),TEXT("이전 사용자 목록의 이름·수치를 유지하고 투영 항목 보충"));
    }
    auto const before = character->CaptureCameraSettings();
    press(TEXT("DeleteCameraPreset"));
    press(TEXT("CameraPresetAccept"));
    record(_namedPresets.Num()==builtInCount && character->CaptureCameraSettings().OrderIndependentCompareEqual(before),TEXT("삭제 후 현재 카메라 구도 유지"));
    Undo();
    record(_namedPresets.Num()==builtInCount+1 && _selectedPreset==userIndex && _presetChoice->GetSelectedOption()==TEXT("전투 사선"),TEXT("삭제 되돌리기로 목록·선택·구도 복구"));
    Reset();
    record(character->CaptureCameraSettings().OrderIndependentCompareEqual(character->GetCameraDefaults()) && _namedPresets[userIndex]._values[TEXT("Fov")]==45,TEXT("B 기본값 복원이 저장된 사용자 프리셋을 덮어쓰지 않음"));
    Undo();
    record(character->GetCameraSetting(TEXT("Fov"))==45,TEXT("기본값 복원 되돌리기"));
    auto const directory = FPaths::GetPath(_presetPath);
    auto const exportPath = directory/TEXT("SingleCamera.json");
    record(ExportSettings(exportPath,error),TEXT("기존 단일 설정 내보내기 유지"));
    EditSetting(TEXT("Fov"),55);
    record(ImportSettings(exportPath,error) && character->GetCameraSetting(TEXT("Fov"))==45,TEXT("기존 단일 설정 불러오기 유지"));
    Undo();
    record(character->GetCameraSetting(TEXT("Fov"))==55,TEXT("불러오기 되돌리기"));
    SelectDefault();
    record(CommitNamedPreset(TEXT("Save"),TEXT("기본값 사본"),error) && !_viewingDefaults && _namedPresets.Last()._values.OrderIndependentCompareEqual(character->GetCameraDefaults()),TEXT("A에서 새로 저장하면 현재 보이는 기본값을 저장하고 B로 전환"));
    auto const corrupt = directory/TEXT("InvalidLibrary.json");
    FFileHelper::SaveStringToFile(TEXT("{\"format\":\"MMO.CameraPresetLibrary\",\"version\":1,\"settingsVersion\":6,\"presets\":[{\"name\":\"오류\",\"settings\":{\"Fov\":999}}]}"),*corrupt);
    auto const count = loaded.Num();
    record(!FCameraNamedPresets::Load(corrupt,loaded,error) && loaded.Num()==count,TEXT("잘못된 파일 거부 및 기존 목록 보존"));
    auto duplicate = _namedPresets;
    auto const duplicateEntry = duplicate.Last();
    duplicate.Add(duplicateEntry);
    record(!FCameraNamedPresets::Save(corrupt,duplicate,error),TEXT("파일 저장에서도 중복 목록 거부"));
    auto full = FCameraNamedPresets::BuiltIns(character->GetCameraDefaults(),character->GetLegacyCameraDefaults());
    for (int32 index=0;index<32;++index)
    {
        full.Add({FString::Printf(TEXT("카메라 %d"),index),original,original,false});
    }
    record(FCameraNamedPresets::Save(corrupt,full,error),TEXT("사용자 프리셋 32개 저장 허용"));
    full.Add({TEXT("초과"),original,original,false});
    record(!FCameraNamedPresets::Save(corrupt,full,error),TEXT("사용자 프리셋 32개 초과 거부"));
    record(character->GetCameraDefaults().OrderIndependentCompareEqual(_namedPresets[0]._values),TEXT("패키지 기본값 불변"));
    SelectNamedPreset(0,error);
    EditSetting(TEXT("Fov"),38);
    auto const report = MakeShared<FJsonObject>();
    report->SetBoolField(TEXT("passed"),passed);
    report->SetArrayField(TEXT("checks"),checks);
    FString json;
    FJsonSerializer::Serialize(report,TJsonWriterFactory<>::Create(&json));
    FFileHelper::SaveStringToFile(json,*(directory/TEXT("results.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    return passed;
#else
    return true;
#endif
}

void UTestLevelHUDWidget::VerifyCameraLibrary(float const deltaSeconds)
{
#if !UE_BUILD_SHIPPING
    _cameraCheckTime += deltaSeconds;
    if (_cameraCheckTime<(_cameraCheckStep==0 ? 5 : 2) || !IsValid(_cameraSettings))
    {
        return;
    }
    _cameraCheckTime = 0;
    auto const directory = FPaths::ProjectSavedDir()/TEXT("CameraPresetVerification");
    auto const shot = [&](FString const& name)
    {
        FScreenshotRequest::RequestScreenshot(directory/name,true,false);
    };
    auto const character = CastChecked<ATestLevelCharacter>(GetOwningPlayerPawn());
    FString error;
    if (_cameraCheckStep==0)
    {
        _cameraCheckPassed = _cameraSettings->VerifyNamedPresets();
        ToggleCameraSettings();
    }
    else if (_cameraCheckStep==1)
    {
        _cameraSettings->ExportSettings(directory/TEXT("AppliedReference.json"),error);
        shot(TEXT("Panel.png"));
    }
    else if (_cameraCheckStep==2)
    {
        auto const presetChoice = CastChecked<UCameraChoiceBox>(_cameraSettings->WidgetTree->FindWidget(TEXT("CameraPresetChoice")));
        presetChoice->SetKeyboardFocus();
        presetChoice->OnSelectionChanged.Broadcast(presetChoice->GetOptionAtIndex(0),ESelectInfo::OnMouseClick);
        auto const close = CastChecked<UButton>(_cameraSettings->WidgetTree->FindWidget(TEXT("ToggleCameraSettings")));
        close->SetKeyboardFocus();
        close->OnClicked.Broadcast();
        auto const viewport = FSlateApplication::Get().GetGameViewport();
        _cameraCheckPassed &= viewport.IsValid() && viewport->HasAnyUserFocus();
        _snowMotionPrevious = character->GetActorLocation();
        FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::W,FModifierKeysState(),0,false,0,0));
        SetRenderOpacity(0);
    }
    else if (_cameraCheckStep==3)
    {
        auto const moved = FVector::Dist2D(_snowMotionPrevious,character->GetActorLocation());
        _cameraCheckPassed &= moved>50;
        FFileHelper::SaveStringToFile(FString::Printf(TEXT("{\"passed\":%s,\"movement_cm\":%.2f}"),moved>50 ? TEXT("true") : TEXT("false"),moved),*(directory/TEXT("keyboard-return.json")));
        FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(EKeys::W,FModifierKeysState(),0,false,0,0));
        character->SetActorLocation(_snowMotionPrevious);
        character->ApplyCameraSettings(character->GetCameraDefaults(),error);
        shot(TEXT("ReferenceLandscape.png"));
    }
    else if (_cameraCheckStep==4)
    {
        SetRenderOpacity(1);
        ToggleCameraSettings();
        CastChecked<UCameraChoiceBox>(_cameraSettings->WidgetTree->FindWidget(TEXT("CameraPresetChoice")))->SetListOpen(true);
    }
    else if (_cameraCheckStep==5)
    {
        shot(TEXT("Dropdown.png"));
    }
    else if (_cameraCheckStep==6)
    {
        CastChecked<UCameraChoiceBox>(_cameraSettings->WidgetTree->FindWidget(TEXT("CameraPresetChoice")))->SetListOpen(false);
        CastChecked<UButton>(_cameraSettings->WidgetTree->FindWidget(TEXT("SaveCameraPreset")))->OnClicked.Broadcast();
    }
    else if (_cameraCheckStep==7)
    {
        shot(TEXT("NamePopup.png"));
    }
    else if (_cameraCheckStep==8)
    {
        CastChecked<UButton>(_cameraSettings->WidgetTree->FindWidget(TEXT("CameraPresetCancel")))->OnClicked.Broadcast();
        ApplyDisplayMode(true,false);
    }
    else if (_cameraCheckStep==9)
    {
        shot(TEXT("PortraitPanel.png"));
    }
    else if (_cameraCheckStep==10)
    {
        ToggleCameraSettings();
        SetRenderOpacity(0);
    }
    else if (_cameraCheckStep==11)
    {
        shot(TEXT("ReferencePortrait.png"));
    }
    else if (_cameraCheckStep==12)
    {
        ApplyDisplayMode(false,false);
        _cameraSettings->EditSetting(TEXT("Projection"),1);
    }
    else if (_cameraCheckStep==13)
    {
        shot(TEXT("OrthographicLandscape.png"));
    }
    else if (_cameraCheckStep==14)
    {
        ApplyDisplayMode(true,false);
    }
    else if (_cameraCheckStep==15)
    {
        shot(TEXT("OrthographicPortrait.png"));
    }
    else if (_cameraCheckStep>=16 && _cameraCheckStep<30)
    {
        auto const sample = (_cameraCheckStep-16)/2;
        if ((_cameraCheckStep-16)%2==0)
        {
            ApplyDisplayMode(false,false);
            auto const presetChoice = CastChecked<UCameraChoiceBox>(_cameraSettings->WidgetTree->FindWidget(TEXT("CameraPresetChoice")));
            presetChoice->OnSelectionChanged.Broadcast(presetChoice->GetOptionAtIndex(sample+3),ESelectInfo::OnMouseClick);
        }
        else
        {
            shot(FString::Printf(TEXT("Candidate%d.png"),sample+1));
            _cameraCheckPassed &= _cameraSettings->ExportSettings(directory/FString::Printf(TEXT("Candidate%d.json"),sample+1),error);
        }
    }
    else
    {
        ApplyDisplayMode(false,false);
        FPlatformMisc::RequestExitWithStatus(false,_cameraCheckPassed ? 0 : 1);
    }
    ++_cameraCheckStep;
#endif
}


