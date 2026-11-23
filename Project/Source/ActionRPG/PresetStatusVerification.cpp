#include "TestLevelHUDWidget.h"
#include "CameraSettingsWidget.h"
#include "GraphicsSettingsComponent.h"
#include "TestLevelCharacter.h"
#include "ScreenshotModeComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Slate/SceneViewport.h"
#include "Slate/SGameLayerManager.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Serialization/JsonSerializer.h"
#include "Dom/JsonObject.h"
#include "UnrealClient.h"

void UTestLevelHUDWidget::VerifyPresetStatus(float const deltaSeconds)
{
#if !UE_BUILD_SHIPPING
    _presetStatusCheckElapsed+=deltaSeconds;
    if (_presetStatusCheckElapsed<(_presetStatusCheckStep==0 ? 5 : 2))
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
        _presetStatusChecks.Add(MakeShared<FJsonValueObject>(entry));
    };
    auto const directory=FPaths::ProjectSavedDir()/TEXT("PresetStatusVerification");
    IFileManager::Get().MakeDirectory(*directory,true);
    auto const shot=[&](FString const& name)
    {
        FScreenshotRequest::RequestScreenshot(directory/(name+TEXT(".png")),true,false);
    };
    auto const refresh=[&]() { UpdatePresetStatus(1); };
    auto const cameraText=[&]() { return _cameraPresetStatus->GetText().ToString(); };
    auto const character=CastChecked<ATestLevelCharacter>(GetOwningPlayerPawn());
    TObjectPtr<UGraphicsSettingsComponent> const graphics=character->FindComponentByClass<UGraphicsSettingsComponent>();
    FString error;
    auto const bounds=[](UWidget const& widget)
    {
        auto const geometry=widget.GetCachedGeometry();
        return FBox2D(geometry.LocalToAbsolute(FVector2D::ZeroVector),geometry.LocalToAbsolute(geometry.GetLocalSize()));
    };
    if (_presetStatusCheckStep==0)
    {
        refresh();
        record(cameraText()==TEXT("사용자 설정 · 넓은 사선"),TEXT("실행 직후 현재 기본 카메라 이름 표시"));
        record(!_styleLabel->GetText().ToString().StartsWith(TEXT("그래픽 ·")),TEXT("이전 그래픽 접두사 제거"));
        record(_styleIndicator->GetVisibility()==ESlateVisibility::HitTestInvisible,TEXT("상태 표시는 게임 입력을 가로채지 않음"));
        auto const status=bounds(*_styleIndicator);
        auto const currency=bounds(*_paths[TEXT("CurrencyBar")]);
        record(status.Min.Y>currency.Max.Y && FMath::IsNearlyEqual(status.GetCenter().X,currency.GetCenter().X,2),TEXT("가로 재화 아래 중앙 정렬과 겹침 방지"));
        record(!status.Intersect(bounds(*_paths[TEXT("Minimap")])) && !status.Intersect(bounds(*_paths[TEXT("PlayerPanel")])) ,TEXT("기존 미니맵 위 위치를 비우고 상태창과 분리"));
        graphics->SelectStyle(1);
        refresh();
        record(_styleLabel->GetText().ToString()==TEXT("젤다풍"),TEXT("아트풍 선택 즉시 상태 표시"));
        record(_cameraSettings->SelectNamedPreset(3,error),TEXT("균형형 선택"));
        refresh();
        record(cameraText()==TEXT("균형형 · 일반 플레이"),TEXT("카메라 기본 제공 참고 게임명 생략"));
        _cameraSettings->EditSetting(TEXT("Fov"),56);
        refresh();
        record(cameraText()==TEXT("균형형 · 일반 플레이 · 조정됨"),TEXT("프리셋 수치 변경에 조정됨 표시"));
        _cameraSettings->SelectDefault();
        refresh();
        record(cameraText()==TEXT("사용자 설정 · 넓은 사선"),TEXT("A 비교 시 실제 적용된 기본 구도 이름 표시"));
        _cameraSettings->SelectCandidate();
        refresh();
        record(cameraText().Contains(TEXT("균형형")) && cameraText().EndsWith(TEXT("조정됨")),TEXT("B 복귀 시 편집 프리셋 표시 복구"));
        record(_cameraSettings->CommitNamedPreset(TEXT("Save"),TEXT("사용자 카메라 (괄호 유지)"),error),TEXT("사용자 카메라 저장"));
        refresh();
        record(cameraText()==TEXT("사용자 카메라 (괄호 유지)"),TEXT("사용자 이름은 괄호까지 그대로 표시"));
        _cameraSettings->CommitNamedPreset(TEXT("Rename"),TEXT("변경한 이름"),error);
        refresh();
        record(cameraText()==TEXT("변경한 이름"),TEXT("프리셋 이름 변경 반영"));
        _cameraSettings->EditSetting(TEXT("Fov"),57);
        refresh();
        record(cameraText().EndsWith(TEXT("조정됨")),TEXT("사용자 프리셋 편집 표시"));
        _cameraSettings->CommitNamedPreset(TEXT("Overwrite"),TEXT(""),error);
        refresh();
        record(cameraText()==TEXT("변경한 이름"),TEXT("덮어쓰기 후 조정 표시 해제"));
        _cameraSettings->CommitNamedPreset(TEXT("Delete"),TEXT(""),error);
        refresh();
        record(cameraText().StartsWith(TEXT("사용자 설정 · 넓은 사선")) && cameraText().EndsWith(TEXT("조정됨")),TEXT("삭제 후 유지된 화면과 선택 이름의 차이 표시"));
        _cameraSettings->Undo();
        refresh();
        record(cameraText()==TEXT("변경한 이름"),TEXT("삭제 되돌리기 후 표시 복구"));
        graphics->Edit(TEXT("Brightness"),1.1F);
        refresh();
        record(_styleLabel->GetText().ToString()==TEXT("젤다풍 · 조정됨"),TEXT("아트풍 세부 조정 표시"));
        graphics->SelectDefaults(true);
        refresh();
        record(!_styleLabel->GetText().ToString().Contains(TEXT("조정됨")),TEXT("그래픽 A 기본값에서는 조정 표시 해제"));
        graphics->SelectDefaults(false);
        refresh();
        record(_styleLabel->GetText().ToString().Contains(TEXT("조정됨")),TEXT("그래픽 B 복귀 시 조정 표시 복원"));
        graphics->ResetCandidate();
        graphics->SelectStyle(1);
        _cameraSettings->SelectDefault();
        refresh();
    }
    else if (_presetStatusCheckStep==1)
    {
        shot(TEXT("Landscape"));
    }
    else if (_presetStatusCheckStep==2)
    {
        _cameraSettings->SelectNamedPreset(7,error);
        _cameraSettings->EditSetting(TEXT("Fov"),71);
        refresh();
        record(cameraText()==TEXT("광역형 · 전장 관찰 · 조정됨"),TEXT("긴 참고 게임명 프리셋 간략 표시"));
    }
    else if (_presetStatusCheckStep==3)
    {
        shot(TEXT("Modified"));
    }
    else if (_presetStatusCheckStep==4)
    {
        ApplyDisplayMode(true,false);
        if (GEngine && GEngine->GameViewport && GEngine->GameViewport->GetGameViewport())
        {
            GEngine->GameViewport->GetGameViewport()->ResizeFrame(900,1600,EWindowMode::Windowed);
        }
    }
    else if (_presetStatusCheckStep==5)
    {
        auto const status=bounds(*_styleIndicator);
        record(_portraitApplied && _styleIndicator->GetVisibility()==ESlateVisibility::HitTestInvisible,TEXT("세로 모드에서도 두 줄 상태 표시"));
        record(status.Min.Y>bounds(*_paths[TEXT("CurrencyBar")]).Max.Y && status.Max.Y<bounds(*_paths[TEXT("QuestPanel")]).Min.Y,TEXT("세로 재화와 의뢰 사이 독립 공간 확보"));
        record(!status.Intersect(bounds(*_paths[TEXT("Minimap")])),TEXT("세로 상태와 미니맵 겹침 없음"));
        record(cameraText().Contains(TEXT("광역형")) && cameraText().Contains(TEXT("조정됨")),TEXT("회전 후 현재 선택·조정 상태 보존"));
        shot(TEXT("Portrait"));
    }
    else if (_presetStatusCheckStep==6)
    {
        ApplyDisplayMode(false,false);
        if (GEngine && GEngine->GameViewport && GEngine->GameViewport->GetGameViewport())
        {
            GEngine->GameViewport->GetGameViewport()->ResizeFrame(1600,900,EWindowMode::Windowed);
        }
    }
    else
    {
        record(!_portraitApplied && bounds(*_styleIndicator).Min.Y>bounds(*_paths[TEXT("CurrencyBar")]).Max.Y,TEXT("가로 복귀 후 상단 중앙 배치 복원"));
        TObjectPtr<UScreenshotModeComponent> const mode=character->FindComponentByClass<UScreenshotModeComponent>();
        mode->SetScreenshotActive(true);
        record(mode->IsScreenshotActive() && !GEngine->GameViewport->GetGameLayerManager()->AsWidget()->GetVisibility().IsVisible(),TEXT("UI 없는 촬영 모드에서 상태 표시도 함께 숨김"));
        mode->SetScreenshotActive(false);
        record(!mode->IsScreenshotActive() && GEngine->GameViewport->GetGameLayerManager()->AsWidget()->GetVisibility().IsVisible(),TEXT("촬영 모드 종료 후 HUD 복구"));
        auto const report=MakeShared<FJsonObject>();
        report->SetBoolField(TEXT("passed"),_presetStatusCheckPassed);
        report->SetArrayField(TEXT("checks"),_presetStatusChecks);
        FString json;
        FJsonSerializer::Serialize(report,TJsonWriterFactory<>::Create(&json));
        FFileHelper::SaveStringToFile(json,*(directory/TEXT("results.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FPlatformMisc::RequestExitWithStatus(false,_presetStatusCheckPassed ? 0 : 1);
    }
    ++_presetStatusCheckStep;
#endif
}
