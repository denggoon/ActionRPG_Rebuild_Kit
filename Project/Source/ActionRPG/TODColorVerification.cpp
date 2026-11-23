#include "TimeOfDaySettingsWidget.h"
#include "TimeOfDayController.h"
#include "TimeOfDayProfile.h"
#include "TODColorPickerWidget.h"
#include "TestLevelHUDWidget.h"
#include "WorldTimeSubsystem.h"
#include "Components/SpinBox.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CheckBox.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "UnrealClient.h"
#include <limits>
#include "Components/MeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "WaterSurfaceData.h"
#include "Components/StaticMeshComponent.h"

bool UTimeOfDaySettingsWidget::VerifyColors()
{
#if !UE_BUILD_SHIPPING
	TArray<TSharedPtr<FJsonValue>> results;
	bool passed = true;
	auto const record = [&](bool const success, FString const& label)
	{
		passed &= success;
		auto const row = MakeShared<FJsonObject>();
		row->SetStringField(TEXT("label"), label);
		row->SetBoolField(TEXT("passed"), success);
		results.Add(MakeShared<FJsonValueObject>(row));
		UE_LOG(LogTemp, Display, TEXT("TOD 색상 검사 %s: %s"), *label, success ? TEXT("통과") : TEXT("실패"));
	};
	auto const initial = _controller->GetSettings();
	auto const candidate = _candidate;
	auto const selected = _defaultSelected;
	auto const phase = _colorPhase;
	auto const initialHour = _controller->GetClock()->GetHour();
	auto const initialPaused = _controller->GetClock()->IsPaused();
	FString error;
	for (auto const& color : GetTODColors())
	{
		auto const defaults = GetTODDefaults();
		record(GetTODColor(defaults, color._id, TEXT("Dawn")).Equals(color._dawn, .000001F)
			&& GetTODColor(defaults, color._id, TEXT("Dusk")).Equals(color._dusk, .000001F), color._label + TEXT(" 기존 새벽·노을 색 보존"));
	}
	Execute(TEXT("Default"));
	_colorPhase = TEXT("Dusk");
	auto const defaults = _controller->GetDefaults();
	OpenColor(TEXT("Presentation"));
	_colorPicker->Finish(true);
	record(_defaultSelected && _controller->GetSettings().OrderIndependentCompareEqual(defaults), TEXT("HDR 색상 팝업을 편집 없이 적용해도 기본값 보존"));
	OpenColor(TEXT("Horizon"));
	record(_colorPicker->SetHex(TEXT("#FF7638")), TEXT("HEX 입력 허용"));
	auto const orange = FLinearColor::FromSRGBColor(FColor(255, 118, 56));
	record(_colorPicker->GetColor().Equals(orange) && !_defaultSelected, TEXT("sRGB 입력 변환과 A에서 B 자동 전환"));
	record(GetTODColor(_controller->GetSettings(), TEXT("Horizon"), TEXT("Dawn")).Equals(GetTODColor(defaults, TEXT("Horizon"), TEXT("Dawn")))
		&& GetTODColor(_controller->GetSettings(), TEXT("Sun"), TEXT("Dusk")).Equals(GetTODColor(defaults, TEXT("Sun"), TEXT("Dusk"))), TEXT("선택한 시간대와 대상의 색만 변경"));
	TObjectPtr<USpinBox> const red = CastChecked<USpinBox>(_colorPicker->WidgetTree->FindWidget(TEXT("ColorNumber0")));
	TObjectPtr<USpinBox> const green = CastChecked<USpinBox>(_colorPicker->WidgetTree->FindWidget(TEXT("ColorNumber1")));
	TObjectPtr<USpinBox> const blue = CastChecked<USpinBox>(_colorPicker->WidgetTree->FindWidget(TEXT("ColorNumber2")));
	record(red->GetValue() == 255 && green->GetValue() == 118 && blue->GetValue() == 56, TEXT("HEX와 RGB 숫자 동기화"));
	red->OnValueChanged.Broadcast(34);
	record(_colorPicker->GetColor().ToFColorSRGB() == FColor(34, 118, 56), TEXT("RGB 조정이 실제 색에 반영"));
	_colorPicker->SelectHSV(240, 1, 1);
	record(_colorPicker->GetColor().ToFColorSRGB() == FColor::Blue, TEXT("컬러피커 HSV 선택을 RGB로 변환"));
	TObjectPtr<USpinBox> const gain = CastChecked<USpinBox>(_colorPicker->WidgetTree->FindWidget(TEXT("ColorNumber3")));
	gain->OnValueChanged.Broadcast(2.5F);
	record(_colorPicker->GetGain() == 2.5F && GetTODColor(_controller->GetSettings(), TEXT("Horizon"), TEXT("Dusk")).B == 2.5F,
		TEXT("색과 별도의 HDR 밝기 배율"));
	_controller->GetClock()->SetHour(defaults[TEXT("Sunset")] - .25F);
	_controller->GetClock()->SetPaused(true);
	_controller->ApplyEnvironment();
	TArray<TObjectPtr<UMeshComponent>> skies;
	_controller->_skySphere.Get()->GetComponents(skies);
	bool appliedSky = false;
	for (auto const sky : skies)
	{
		for (auto const material : sky->GetMaterials())
		{
			TObjectPtr<UMaterialInstanceDynamic> const dynamic = Cast<UMaterialInstanceDynamic>(material);
			appliedSky |= IsValid(dynamic) && dynamic->K2_GetVectorParameterValue(TEXT("Horizon color")).Equals(FLinearColor(0, 0, 2.5F));
		}
	}
	record(appliedSky, TEXT("편집한 HDR 색상이 실제 하늘 재질 파라미터까지 반영"));
	auto const beforeInvalid = _controller->GetSettings();
	record(!_colorPicker->SetHex(TEXT("#XYZ123")) && _controller->GetSettings().OrderIndependentCompareEqual(beforeInvalid), TEXT("잘못된 HEX는 화면 유지"));
	_colorPicker->Finish(true);
	record(IsValid(_colorPicker), TEXT("잘못된 입력 중 적용 차단"));
	_colorPicker->Finish(false);
	record(_defaultSelected && _controller->GetSettings().OrderIndependentCompareEqual(defaults), TEXT("취소하면 A 선택과 화면 복구"));
	OpenColor(TEXT("Horizon"));
	_colorPicker->SetHex(TEXT("36a9ff"));
	_colorPicker->Finish(true);
	auto const edited = _candidate;
	Execute(TEXT("Default"));
	OpenColor(TEXT("Sun"));
	_colorPicker->SetHex(TEXT("#ABCDEF"));
	_colorPicker->Finish(false);
	Execute(TEXT("Candidate"));
	record(_controller->GetSettings().OrderIndependentCompareEqual(edited), TEXT("A에서 색상 편집 취소 후 기존 B 유지"));
	Execute(TEXT("Reset"));
	record(_controller->GetSettings().OrderIndependentCompareEqual(defaults), TEXT("B 초기화에 색상 포함"));
	Execute(TEXT("Undo"));
	record(_controller->GetSettings().OrderIndependentCompareEqual(edited), TEXT("초기화 되돌리기에 색상 포함"));
	auto const directory = FPaths::ProjectSavedDir() / TEXT("TODColorVerification");
	IFileManager::Get().MakeDirectory(*directory, true);
	auto const path = directory / TEXT("색상후보.json");
	TMap<FName, float> loaded;
	record(ExportPreset(path, error) && _controller->LoadPreset(path, loaded, error) && loaded.OrderIndependentCompareEqual(edited), TEXT("버전 2 색상 JSON 왕복 보존"));
	auto const legacy = MakeShared<FJsonObject>();
	legacy->SetStringField(TEXT("format"), TEXT("MMO.TimeOfDay"));
	legacy->SetNumberField(TEXT("version"), 1);
	auto const numbers = MakeShared<FJsonObject>();
	for (auto const& setting : GetTODSettings())
	{
		numbers->SetNumberField(setting._id.ToString(), defaults[setting._id]);
	}
	legacy->SetObjectField(TEXT("settings"), numbers);
	FString text;
	FJsonSerializer::Serialize(legacy, TJsonWriterFactory<>::Create(&text));
	FFileHelper::SaveStringToFile(text, *path);
	record(_controller->LoadPreset(path, loaded, error) && loaded.OrderIndependentCompareEqual(GetTODDefaults()), TEXT("버전 1 파일은 기존 색 기본값으로 호환"));
	auto invalid = edited;
	invalid.Remove(TEXT("DuskHorizonR"));
	record(!ValidateTODSettings(invalid, error), TEXT("일부 색상 누락 거부"));
	invalid = edited;
	invalid[TEXT("DuskHorizonR")] = 2;
	record(!ValidateTODSettings(invalid, error), TEXT("색상 범위 초과 거부"));
	invalid = edited;
	invalid[TEXT("DuskHorizonI")] = std::numeric_limits<float>::infinity();
	record(!ValidateTODSettings(invalid, error), TEXT("유효하지 않은 밝기 거부"));
    auto legacyWater = GetTODDefaults();
    TArray<FName> removeKeys;
    for (auto const& pair : legacyWater)
    {
        auto const name = pair.Key.ToString();
        if (name.StartsWith(TEXT("WaterFoam")) || name.StartsWith(TEXT("DawnFoam")) || name.StartsWith(TEXT("DuskFoam")))
        {
            removeKeys.Add(pair.Key);
        }
    }
    for (auto const key : removeKeys)
    {
        legacyWater.Remove(key);
    }
    auto const oldWater = legacyWater;
    record(legacyWater.Num()==108 && UpgradeTODSettings(legacyWater,error) && legacyWater.OrderIndependentCompareEqual(GetTODDefaults()),TEXT("기존 108개 TOD 값 보존과 새 기본값 보충"));
    auto const oldFile = MakeShared<FJsonObject>();
    oldFile->SetStringField(TEXT("format"),TEXT("MMO.TimeOfDay"));
    oldFile->SetNumberField(TEXT("version"),6);
    auto const oldNumbers = MakeShared<FJsonObject>();
    for (auto const& pair : oldWater)
    {
        oldNumbers->SetNumberField(pair.Key.ToString(),pair.Value);
    }
    oldFile->SetObjectField(TEXT("settings"),oldNumbers);
    FJsonSerializer::Serialize(oldFile,TJsonWriterFactory<>::Create(&text));
    FFileHelper::SaveStringToFile(text,*path);
    record(_controller->LoadPreset(path,loaded,error) && loaded.OrderIndependentCompareEqual(GetTODDefaults()),TEXT("버전 6 파일에 수면 전용 기본값 보충"));
    _colorPhase=TEXT("Dusk");
    OpenColor(TEXT("Foam"));
    record(_colorPicker->SetHex(TEXT("#36BFFF")),TEXT("물가 컬러피커 HEX 입력"));
    _colorPicker->Finish(true);
    Edit(TEXT("WaterFoamLighting"),0);
    Edit(TEXT("WaterFoamReflection"),0);
    _controller->GetClock()->SetHour(defaults[TEXT("Sunset") ]-.25F);
    _controller->ApplyEnvironment();
    int32 waterCount=0;
    bool waterApplied=true;
    for (TActorIterator<AActor> actor(GetWorld());actor;++actor)
    {
        TInlineComponentArray<TObjectPtr<UMeshComponent>> components;
        actor->GetComponents(components);
        for (auto const& component : components)
        {
            for (auto const source : component->GetMaterials())
            {
                TObjectPtr<UMaterialInstanceDynamic> const material=Cast<UMaterialInstanceDynamic>(source);
                float value=0;
                if (IsValid(material) && material->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("TODFoamLighting")),value))
                {
                    ++waterCount;
                    waterApplied &= value==0 && material->K2_GetScalarParameterValue(TEXT("TODFoamReflection"))==0
                        && material->K2_GetVectorParameterValue(TEXT("Foam color")).Equals(FLinearColor::FromSRGBColor(FColor(54,191,255)),.001F);
                }
            }
        }
    }
    record(waterCount>0 && waterApplied,TEXT("수면 재질까지 전용 색상·조명·반사 적용"));
    auto const waterEdited=_controller->GetSettings();
    Execute(TEXT("Default"));
    Execute(TEXT("Candidate"));
    record(_controller->GetSettings().OrderIndependentCompareEqual(waterEdited),TEXT("물가 색상·조명·반사 A/B 복원"));
    record(_controller->SavePreset(path,waterEdited,error) && _controller->LoadPreset(path,loaded,error) && loaded.OrderIndependentCompareEqual(waterEdited),TEXT("물가 전용 값 파일 저장·불러오기"));
	_controller->GetClock()->SetHour(initialHour);
	_controller->GetClock()->SetPaused(initialPaused);
	_controller->ApplySettings(initial, error);
	_candidate = candidate;
	_defaultSelected = selected;
	_colorPhase = phase;
	Refresh();
	auto const report = MakeShared<FJsonObject>();
	report->SetBoolField(TEXT("passed"), passed);
	report->SetNumberField(TEXT("checks"), results.Num());
	report->SetArrayField(TEXT("results"), results);
	FJsonSerializer::Serialize(report, TJsonWriterFactory<>::Create(&text));
	FFileHelper::SaveStringToFile(text, *(directory / TEXT("results.json")));
	return passed;
#else
	return false;
#endif
}

void UTestLevelHUDWidget::VerifyTODColors(float const deltaSeconds)
{
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("VerifyWaterFoam")))
    {
        _todCheckElapsed+=deltaSeconds;
        if (_todCheckElapsed<(_todCheckStep==0?6.0F:2.0F))
        {
            return;
        }
        _todCheckElapsed=0;
        auto const directory=FPaths::ProjectSavedDir()/TEXT("WaterFoamVerification");
        if (_todCheckStep==0)
        {
            IFileManager::Get().MakeDirectory(*directory,true);
            _todCheckPassed=_todSettings->VerifyColors();
            for (TActorIterator<ATimeOfDayController> controller(GetWorld());controller;++controller)
            {
                auto values=controller->GetDefaults();
                values[TEXT("WaterFoamLighting")]=1;
                values[TEXT("WaterFoamReflection")]=1;
                SetTODColor(values,TODColorKey(TEXT("Presentation"),TEXT("Dusk")),FLinearColor::White,1);
                FString error;
                controller->GetClock()->SetHour(values[TEXT("Sunset") ]-.25F);
                controller->GetClock()->SetPaused(true);
                _todCheckPassed &= controller->ApplySettings(values,error);
                break;
            }
            bool cameraReady=false;
            TObjectPtr<UWaterSurfaceData> const water=LoadObject<UWaterSurfaceData>(nullptr,TEXT("/Game/Environment/Water/DA_MainSet31_MMO.DA_MainSet31_MMO"));
            if (IsValid(water))
            {
                for (int32 index=0;index<water->_triangles.Num();index+=FMath::Max(1,water->_triangles.Num()/128))
                {
                    auto const& triangle=water->_triangles[index];
                    auto const center=(triangle._a+triangle._b+triangle._c)/3;
                    auto const position=center+FVector(450,-650,1000);
                    FCollisionQueryParams query;
                    query.bTraceComplex=true;
                    query.AddIgnoredActor(GetOwningPlayerPawn());
                    FHitResult hit;
                    if (GetWorld()->LineTraceSingleByChannel(hit,position,center+FVector(0,0,30),ECC_Visibility,query))
                    {
                        continue;
                    }
                    TObjectPtr<ACameraActor> const camera=GetWorld()->SpawnActor<ACameraActor>(position,(center-position).Rotation());
                    camera->GetCameraComponent()->SetFieldOfView(65);
                    GetOwningPlayer()->SetViewTarget(camera);
                    GetOwningPlayerPawn()->SetActorHiddenInGame(true);
                    cameraReady=true;
                    break;
                }
            }
            _todCheckPassed &= cameraReady;
        }
        else if (_todCheckStep==1 || _todCheckStep==3 || _todCheckStep==5 || _todCheckStep==7)
        {
            auto const name=_todCheckStep==1?TEXT("Original"):_todCheckStep==3?TEXT("Neutral"):_todCheckStep==5?TEXT("Blue"):TEXT("Picker");
            FScreenshotRequest::RequestScreenshot(directory/(FString(name)+TEXT(".png")),_todCheckStep==7,false);
        }
        else if (_todCheckStep==2)
        {
            _todSettings->Edit(TEXT("WaterFoamLighting"),0);
            _todSettings->Edit(TEXT("WaterFoamReflection"),0);
        }
        else if (_todCheckStep==4)
        {
            _todSettings->Execute(TEXT("DuskColors"));
            _todSettings->OpenColor(TEXT("Foam"));
            _todSettings->GetColorPicker()->SetHex(TEXT("#36BFFF"));
            _todSettings->GetColorPicker()->Finish(true);
        }
        else if (_todCheckStep==6)
        {
            ToggleTODSettings();
            _todSettings->Execute(TEXT("LightTab"));
            _todSettings->OpenColor(TEXT("Foam"));
        }
        else
        {
            FFileHelper::SaveStringToFile(_todCheckPassed?TEXT("{\"passed\":true}"):TEXT("{\"passed\":false}"),*(directory/TEXT("runtime.json")));
            FPlatformMisc::RequestExit(false);
        }
        ++_todCheckStep;
        return;
    }
	_todCheckElapsed += deltaSeconds;
	if (_todCheckElapsed < (_todCheckStep == 0 ? 6.0F : 1.0F))
	{
		return;
	}
	_todCheckElapsed = 0;
	auto const directory = FPaths::ProjectSavedDir() / TEXT("TODColorVerification");
	if (_todCheckStep == 0)
	{
		_todCheckPassed = _todSettings->VerifyColors();
		ToggleTODSettings();
		_todSettings->Execute(TEXT("LightTab"));
		_todSettings->Execute(TEXT("DuskColors"));
		_todSettings->Execute(TEXT("ColorTimePreview"));
	}
	else if (_todCheckStep == 1 || _todCheckStep == 3 || _todCheckStep == 5 || _todCheckStep == 7 || _todCheckStep == 11)
	{
		auto const name = _todCheckStep == 1 ? TEXT("PaletteDusk") : _todCheckStep == 3 ? TEXT("PickerDusk") :
			_todCheckStep == 5 ? TEXT("PickerBlue") : _todCheckStep == 7 ? TEXT("Cancelled") : TEXT("PickerPortrait");
		FScreenshotRequest::RequestScreenshot(directory / (FString(name) + TEXT(".png")), true, false);
		if (_todCheckStep == 3 || _todCheckStep == 11)
		{
			auto const picker = _todSettings->GetColorPicker();
			_todCheckPassed &= IsTODColorEditing();
			auto const viewport = UWidgetLayoutLibrary::GetViewportSize(this) / UWidgetLayoutLibrary::GetViewportScale(this);
			auto const bounds = picker->GetPopupBounds();
			_todCheckPassed &= bounds.Min.X >= 0 && bounds.Min.Y >= 0 && bounds.Max.X <= viewport.X && bounds.Max.Y <= viewport.Y;
		}
	}
	else if (_todCheckStep == 2 || _todCheckStep == 10)
	{
		_todSettings->OpenColor(TEXT("Horizon"));
	}
	else if (_todCheckStep == 4)
	{
		_todSettings->GetColorPicker()->SetHex(TEXT("#36A9FF"));
	}
	else if (_todCheckStep == 6)
	{
		_todSettings->GetColorPicker()->Finish(false);
	}
	else if (_todCheckStep == 8)
	{
		ExecuteAction(TEXT("TogglePortraitMode"), TEXT(""), 0);
	}
	else if (_todCheckStep == 9)
	{
		_todSettings->Execute(TEXT("DawnColors"));
		_todSettings->Execute(TEXT("ColorTimePreview"));
	}
	else
	{
		if (IsValid(_todSettings->GetColorPicker()))
		{
			_todSettings->GetColorPicker()->Finish(false);
		}
		FFileHelper::SaveStringToFile(_todCheckPassed ? TEXT("{\"passed\":true,\"captures\":5}") : TEXT("{\"passed\":false}"), *(directory / TEXT("runtime.json")));
		FPlatformMisc::RequestExit(false);
	}
	++_todCheckStep;
#endif
}
