#include "TestLevelHUDWidget.h"
#include "TestLevelCharacter.h"
#include "CameraSettingsWidget.h"
#include "CameraNamedPresets.h"
#include "GraphicsSettingsComponent.h"
#include "CharacterDodgeComponent.h"
#include "InputHelpWidget.h"
#include "GameplayInputPolicy.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Framework/Application/SlateApplication.h"
#include "Engine/Engine.h"
#include "Engine/Console.h"
#include "Engine/GameViewportClient.h"
#include "Slate/SceneViewport.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Serialization/JsonSerializer.h"
#include "Dom/JsonObject.h"
#include "UnrealClient.h"

void UTestLevelHUDWidget::VerifyPresetCycle(float const deltaSeconds)
{
#if !UE_BUILD_SHIPPING
    _presetStatusCheckElapsed+=deltaSeconds;
    if (_presetStatusCheckElapsed<(_presetStatusCheckStep==0 ? 5 : 1))
    {
        return;
    }
    _presetStatusCheckElapsed=0;
    auto const record=[&](bool const passed,FString const& label)
    {
        _presetStatusCheckPassed&=passed;
        auto const entry=MakeShared<FJsonObject>();
        entry->SetBoolField(TEXT("passed"),passed);
        entry->SetStringField(TEXT("label"),label);
        entry->SetStringField(TEXT("camera"),_cameraSettings->GetPresetStatusLabel());
        auto const focused=FSlateApplication::Get().GetUserFocusedWidget(0);
        entry->SetStringField(TEXT("focus"),focused.IsValid() ? focused->GetTypeAsString() : TEXT("없음"));
        _presetStatusChecks.Add(MakeShared<FJsonValueObject>(entry));
    };
    auto const key=[&](FKey const value,bool const pressed,bool const repeat=false)
    {
        FKeyEvent const event(value,FModifierKeysState(),0,repeat,0,0);
        if (pressed)
        {
            FSlateApplication::Get().ProcessKeyDownEvent(event);
        }
        else
        {
            FSlateApplication::Get().ProcessKeyUpEvent(event);
        }
    };
    auto const directory=FPaths::ProjectSavedDir()/TEXT("PresetCycleVerification");
    IFileManager::Get().MakeDirectory(*directory,true);
    auto const shot=[&](FString const& name)
    {
        FScreenshotRequest::RequestScreenshot(directory/(name+TEXT(".png")),true,false);
    };
    auto const character=CastChecked<ATestLevelCharacter>(GetOwningPlayerPawn());
    TObjectPtr<UGraphicsSettingsComponent> const graphics=character->FindComponentByClass<UGraphicsSettingsComponent>();
    auto const builtIns=FCameraNamedPresets::BuiltIns(character->GetCameraDefaults(),character->GetLegacyCameraDefaults()).Num();
    FString error;
    if (_presetStatusCheckStep==0)
    {
        _inputHelp->RefreshBindings();
        record(_inputHelp->HasBinding(EKeys::F2,TEXT("Style")) && _inputHelp->HasBinding(EKeys::F3,TEXT("CameraPreset")),TEXT("입력 에셋과 도움말의 F2·F3 연결"));
        record(!_inputHelp->HasBinding(EKeys::T,TEXT("Style")),TEXT("T의 기존 화풍 매핑 제거"));
        record(_inputHelp->HasBinding(EKeys::LeftShift,TEXT("Dodge")),TEXT("Shift 구르기 매핑 유지"));
        graphics->SelectStyle(0);
        _cameraSettings->SelectNamedPreset(0,error);
        FSlateApplication::Get().SetAllUserFocusToGameViewport();
        key(EKeys::F2,true);
    }
    else if (_presetStatusCheckStep==1)
    {
        record(graphics->GetSelectedPreset()==1,TEXT("실제 F2 입력으로 다음 아트풍 전환"));
        key(EKeys::F2,true,true);
    }
    else if (_presetStatusCheckStep==2)
    {
        record(graphics->GetSelectedPreset()==1,TEXT("F2 유지·키 반복 입력은 추가 전환하지 않음"));
        key(EKeys::F2,false);
        key(EKeys::F3,true);
    }
    else if (_presetStatusCheckStep==3)
    {
        record(_cameraSettings->GetPresetStatusLabel()==TEXT("기존 카메라 · 탐험"),TEXT("실제 F3 입력으로 다음 카메라 전환"));
        key(EKeys::F3,true,true);
    }
    else if (_presetStatusCheckStep==4)
    {
        record(_cameraSettings->GetPresetStatusLabel()==TEXT("기존 카메라 · 탐험"),TEXT("F3 유지·키 반복 입력은 추가 전환하지 않음"));
        key(EKeys::F3,false);
        key(EKeys::T,true);
    }
    else if (_presetStatusCheckStep==5)
    {
        record(graphics->GetSelectedPreset()==1,TEXT("T 입력으로 아트풍이 바뀌지 않음"));
        key(EKeys::T,false);
        _cameraSettings->EditSetting(TEXT("Fov"),49);
        key(EKeys::F3,true);
    }
    else if (_presetStatusCheckStep==6)
    {
        record(_cameraSettings->GetPresetStatusLabel()==TEXT("참고 영상 · 높은 사선"),TEXT("다시 누르면 다음 카메라로 한 칸 전환"));
        key(EKeys::F3,false);
        TObjectPtr<UCharacterDodgeComponent> const dodge=character->FindComponentByClass<UCharacterDodgeComponent>();
        record(!dodge->IsDodging(),TEXT("프리셋 전환이 구르기를 실행하지 않음"));
        record(_cameraSettings->CommitNamedPreset(TEXT("Save"),TEXT("카메라 순환 검사"),error),TEXT("순환 목록에 사용자 카메라 추가"));
    }
    else if (_presetStatusCheckStep==7)
    {
        key(EKeys::F3,true);
    }
    else if (_presetStatusCheckStep==8)
    {
        record(_cameraSettings->GetPresetStatusLabel()==TEXT("사용자 설정 · 넓은 사선"),TEXT("사용자 마지막 카메라 다음은 첫 프리셋"));
        key(EKeys::F3,false);
        for (int32 index=0;index<builtIns+1;++index)
        {
            _cameraSettings->SelectNextPreset(error);
        }
        record(_cameraSettings->GetPresetStatusLabel()==TEXT("사용자 설정 · 넓은 사선"),TEXT("사용자 항목을 포함한 전체 카메라 목록 한 바퀴 순환"));
        _cameraSettings->SelectNextPreset(error);
        record(character->GetCameraSetting(TEXT("Fov"))==49,TEXT("순환 뒤 카메라 미저장 편집값 보존"));
        _cameraSettings->SelectNamedPreset(builtIns,error);
        _cameraSettings->EditSetting(TEXT("Fov"),39);
        for (int32 index=0;index<builtIns+1;++index)
        {
            _cameraSettings->SelectNextPreset(error);
        }
        record(character->GetCameraSetting(TEXT("Fov"))==39 && _cameraSettings->GetPresetStatusLabel().Contains(TEXT("조정됨")),TEXT("사용자 카메라 편집값과 상태 표시도 순환 후 복원"));
        _cameraSettings->CommitNamedPreset(TEXT("Delete"),TEXT(""),error);
        _cameraSettings->SelectDefault();
        graphics->Edit(TEXT("Contrast"),1.13F);
        record(graphics->SaveUserPreset(TEXT("그래픽 순환 검사"),false,error),TEXT("순환 목록에 사용자 아트풍 추가"));
        graphics->SelectStyle(3);
        key(EKeys::F2,true);
    }
    else if (_presetStatusCheckStep==9)
    {
        record(graphics->GetSelectedPreset()==4 && graphics->IsUserPreset(),TEXT("F2가 기본 제공 마지막 다음에 사용자 아트풍 선택"));
        key(EKeys::F2,false);
        graphics->Edit(TEXT("Brightness"),.9F);
    }
    else if (_presetStatusCheckStep==10)
    {
        key(EKeys::F2,true);
    }
    else if (_presetStatusCheckStep==11)
    {
        record(graphics->GetSelectedPreset()==0,TEXT("사용자 마지막 아트풍 다음은 첫 프리셋"));
        key(EKeys::F2,false);
        for (int32 index=0;index<graphics->GetPresetNames().Num();++index)
        {
            graphics->SelectNextPreset();
        }
        record(graphics->GetSelectedPreset()==0,TEXT("사용자 항목을 포함한 전체 아트풍 목록 한 바퀴 순환"));
        graphics->SelectNextPreset();
        record(FMath::IsNearlyEqual(graphics->GetValue(TEXT("Contrast")),1.13F),TEXT("기본 제공 아트풍의 미저장 조정값 유지"));
        graphics->SelectUserPreset(0);
        record(FMath::IsNearlyEqual(graphics->GetValue(TEXT("Brightness")),.9F) && graphics->IsModified(),TEXT("사용자 아트풍 미저장 편집값 유지"));
        ToggleCameraSettings();
    }
    else if (_presetStatusCheckStep==12)
    {
        CastChecked<UButton>(_cameraSettings->WidgetTree->FindWidget(TEXT("SaveCameraPreset")))->OnClicked.Broadcast();
    }
    else if (_presetStatusCheckStep==13)
    {
        record(GameplayInput::IsEditingText(),TEXT("실제 프리셋 이름 입력창이 텍스트 입력 소유"));
        key(EKeys::F2,true);
        key(EKeys::F3,true);
    }
    else if (_presetStatusCheckStep==14)
    {
        record(graphics->GetSelectedPreset()==4 && _cameraSettings->GetPresetStatusLabel()==TEXT("사용자 설정 · 넓은 사선"),TEXT("이름 입력 중 F2·F3 전환 차단"));
        key(EKeys::F2,false);
        key(EKeys::F3,false);
        CastChecked<UButton>(_cameraSettings->WidgetTree->FindWidget(TEXT("CameraPresetCancel")))->OnClicked.Broadcast();
        ToggleCameraSettings();
        GEngine->GameViewport->ViewportConsole->FakeGotoState(FName(TEXT("Typing")));
    }
    else if (_presetStatusCheckStep==15)
    {
        key(EKeys::F2,true);
        key(EKeys::F3,true);
    }
    else if (_presetStatusCheckStep==16)
    {
        record(GameplayInput::IsConsoleOpen(*GetOwningPlayer()) && graphics->GetSelectedPreset()==4 && _cameraSettings->GetPresetStatusLabel()==TEXT("사용자 설정 · 넓은 사선"),TEXT("콘솔 입력 중 F2·F3 전환 차단"));
        key(EKeys::F2,false);
        key(EKeys::F3,false);
        GEngine->GameViewport->ViewportConsole->FakeGotoState(NAME_None);
        FSlateApplication::Get().SetAllUserFocusToGameViewport();
    }
    else if (_presetStatusCheckStep==17)
    {
        key(EKeys::F2,true);
        key(EKeys::F3,true);
    }
    else if (_presetStatusCheckStep==18)
    {
        record(graphics->GetSelectedPreset()==0 && _cameraSettings->GetPresetStatusLabel().StartsWith(TEXT("기존 카메라 · 탐험")),TEXT("편집·콘솔 종료 후 두 단축키 입력 복귀"));
        key(EKeys::F2,false);
        key(EKeys::F3,false);
        UpdatePresetStatus(1);
        record(_styleLabel->GetText().ToString().Contains(TEXT("원본")) && _cameraPresetStatus->GetText().ToString().Contains(TEXT("기존 카메라")),TEXT("상단 두 줄 상태 표시가 단축키 선택과 일치"));
        ToggleInputHelp();
        _inputHelp->SelectTab(1);
    }
    else if (_presetStatusCheckStep==19)
    {
        shot(TEXT("HelpLandscape"));
    }
    else if (_presetStatusCheckStep==20)
    {
        ApplyDisplayMode(true,false);
        GEngine->GameViewport->GetGameViewport()->ResizeFrame(900,1600,EWindowMode::Windowed);
    }
    else if (_presetStatusCheckStep==21)
    {
        shot(TEXT("HelpPortrait"));
    }
    else
    {
        auto const result=MakeShared<FJsonObject>();
        result->SetBoolField(TEXT("passed"),_presetStatusCheckPassed);
        result->SetArrayField(TEXT("checks"),_presetStatusChecks);
        FString json;
        FJsonSerializer::Serialize(result,TJsonWriterFactory<>::Create(&json));
        FFileHelper::SaveStringToFile(json,*(directory/TEXT("results.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FPlatformMisc::RequestExitWithStatus(false,_presetStatusCheckPassed ? 0 : 1);
    }
    ++_presetStatusCheckStep;
#endif
}
