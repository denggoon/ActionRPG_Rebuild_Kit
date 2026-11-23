#include "GraphicsSettingsComponent.h"
#include "GraphicsSettingsWidget.h"
#include "GraphicsSetting.h"
#include "GraphicsSettingsParameters.h"
#include "GameplayInputPolicy.h"
#include "CameraSettingsWidget.h"
#include "TestLevelCharacter.h"
#include "TestLevelHUDWidget.h"
#include "WorldTimeSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/MeshComponent.h"
#include "Components/EditableTextBox.h"
#include "Engine/PostProcessVolume.h"
#include "Components/SpinBox.h"
#include "Components/ScrollBox.h"
#include "Components/CheckBox.h"
#include "Components/Slider.h"
#include "Components/WidgetSwitcher.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Blueprint/WidgetTree.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

bool UGraphicsSettingsComponent::Verify()
{
#if !UE_BUILD_SHIPPING
	auto const candidate = _candidate;
	auto const defaults = _viewingDefaults;
	TArray<TSharedPtr<FJsonValue>> results;
	bool passed = true;
	auto const record = [&](bool const success, FString const& label)
	{
		passed &= success;
		auto const result = MakeShared<FJsonObject>();
		result->SetStringField(TEXT("label"), label);
		result->SetBoolField(TEXT("passed"), success);
		results.Add(MakeShared<FJsonValueObject>(result));
		UE_LOG(LogTemp, Display, TEXT("그래픽 설정 검사 %s: %s"), *label, success ? TEXT("통과") : TEXT("실패"));
	};
	FString error;
	// 이전 적용 함수와 새 옵션 조합의 자산 및 색 보정값을 같은 실행에서 비교한다.
	for (int32 index = 0; index < 4; ++index)
	{
		_candidate = _defaults;
		SelectStyle(index);
		BeforeStyleApplied();
		auto const style = static_cast<ETestLevelLookStyle>(index);
		_character->ApplySurfaceLook(style, style);
		_character->ApplyMainSetLook(style);
		auto const previousCamera = _character->_camera->PostProcessSettings;
		auto const previousWeight = _character->_camera->PostProcessBlendWeight;
		TObjectPtr<UObject> previousToon;
		if (IsValid(_character->_mainSetPostProcess))
		{
			previousToon = _character->_mainSetPostProcess->Settings.WeightedBlendables.Array[_character->_mainSetToonIndex].Object;
		}
		TArray<TObjectPtr<UMaterialInterface>> previousMaterials;
		for (auto const& binding : _character->_celBindings)
		{
			previousMaterials.Add(binding._mesh->GetMaterial(binding._slot));
		}
		ApplySelection();
		auto const& current = _character->_camera->PostProcessSettings;
		record(current.ColorSaturation == previousCamera.ColorSaturation && current.ColorContrast == previousCamera.ColorContrast && current.ColorGain == previousCamera.ColorGain && current.ColorGainShadows == previousCamera.ColorGainShadows && current.ColorGainHighlights == previousCamera.ColorGainHighlights && current.bOverride_ColorSaturation == previousCamera.bOverride_ColorSaturation && current.bOverride_ColorContrast == previousCamera.bOverride_ColorContrast && current.bOverride_ColorGain == previousCamera.bOverride_ColorGain && current.FilmGrainIntensity == previousCamera.FilmGrainIntensity && _character->_camera->PostProcessBlendWeight == previousWeight, GetGraphicsStyleName(index) + TEXT(" 기존 색 보정 수치 보존"));
		TObjectPtr<UMaterialInterface> const previousBackground = Cast<UMaterialInterface>(previousToon);
		bool materialsMatch = IsValid(previousBackground) && IsValid(_toonBase) && previousBackground->GetMaterial() == _toonBase->GetMaterial();
		for (auto const& pair : GraphicsParameters::BackgroundScalars())
		{
			float expected = 0;
			float actual = 0;
			previousBackground->GetScalarParameterValue(FHashedMaterialParameterInfo(pair.Value), expected);
			_toonDynamic->GetScalarParameterValue(FHashedMaterialParameterInfo(pair.Value), actual);
			materialsMatch &= FMath::IsNearlyEqual(expected, actual);
		}
		for (auto const& pair : GraphicsParameters::BackgroundColors())
		{
			FLinearColor expected;
			FLinearColor actual;
			previousBackground->GetVectorParameterValue(FHashedMaterialParameterInfo(pair.Value), expected);
			_toonDynamic->GetVectorParameterValue(FHashedMaterialParameterInfo(pair.Value), actual);
			materialsMatch &= expected.Equals(actual);
		}
		for (int32 slot = 0; slot < previousMaterials.Num(); ++slot)
		{
			auto const& binding = _character->_celBindings[slot];
			auto const dynamicIndex = _materials.IndexOfByPredicate([&](auto const& entry) { return entry._mesh == binding._mesh && entry._slot == binding._slot; });
			TObjectPtr<UMaterialInterface> const currentMaterial = binding._mesh->GetMaterial(binding._slot);
			materialsMatch &= previousMaterials[slot] == (_materials.IsValidIndex(dynamicIndex) ? _materials[dynamicIndex]._base : currentMaterial);
		}
		record(materialsMatch, GetGraphicsStyleName(index) + TEXT(" 기존 PC·표면·배경 재질 보존"));
		auto const expectedCamera = current;
		auto const expectedToon = _toonBase;
		SelectStyle(0);
		for (auto const& setting : GetGraphicsSettings())
		{
			if (!GetGraphicsChoices(setting._id).IsEmpty())
			{
				Edit(setting._id, _defaults._styles[index]._values[setting._id]);
			}
		}
		for (auto const& setting : GetGraphicsSettings())
		{
			if (GetGraphicsChoices(setting._id).IsEmpty() && IsSupported(setting._id))
			{
				Edit(setting._id, _defaults._styles[index]._values[setting._id]);
			}
		}
		auto const& manual = _character->_camera->PostProcessSettings;
		bool supportedValuesMatch = true;
		for (auto const& setting : GetGraphicsSettings())
		{
			if (IsSupported(setting._id))
			{
				supportedValuesMatch &= GetValue(setting._id) == _defaults._styles[index]._values[setting._id];
			}
		}
		record(GetStyle() == 0 && supportedValuesMatch && _toonBase == expectedToon && manual.ColorGain == expectedCamera.ColorGain && manual.ColorContrast == expectedCamera.ColorContrast && manual.ColorSaturation == expectedCamera.ColorSaturation && manual.FilmGrainIntensity == expectedCamera.FilmGrainIntensity, GetGraphicsStyleName(index) + TEXT(" 원본에서 옵션·수치로 재현"));
	}
	_candidate = _defaults;
	ApplySelection();
	record(Validate(_defaults, error), TEXT("네 스타일의 기본값과 범위"));
	record(FMath::IsNearlyEqual(_defaults._styles[2]._values[TEXT("CharacterSaturation")], 1.23F), TEXT("마비노기 기존 실제 채도 기본값 유지"));
	record(FMath::IsNearlyEqual(_defaults._styles[2]._values[TEXT("Threshold")], .275F) && FMath::IsNearlyEqual(_defaults._styles[2]._values[TEXT("Softness")], .475F), TEXT("마비노기 기존 명암 범위 유지"));
	record(FMath::IsNearlyEqual(_defaults._styles[3]._values[TEXT("Threshold")], -.45F) && _defaults._styles[3]._values[TEXT("Softness")] == 0, TEXT("트오세 기존 명암 단계 유지"));
	for (int32 style = 0; style < 4; ++style)
	{
		SelectStyle(style);
		Edit(TEXT("Brightness"), .8F + style * .1F);
		Edit(TEXT("Contrast"), .75F + style * .1F);
		if (style != 0)
		{
			Edit(TEXT("CharacterSaturation"), .6F + style * .1F);
			record(!_materials.IsEmpty(), GetGraphicsStyleName(style) + TEXT(" 실행 중 전용 재질 연결"));
			for (auto const& material : _materials)
			{
				float saturation = 0;
				material._dynamic->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Saturation")), saturation);
				record(FMath::IsNearlyEqual(saturation, .6F + style * .1F), TEXT("캐릭터 채도 매개변수 실제 전달"));
			}
		}
	}
	for (int32 style = 0; style < 4; ++style)
	{
		SelectStyle(style);
		record(FMath::IsNearlyEqual(GetValue(TEXT("Brightness")), .8F + style * .1F) && FMath::IsNearlyEqual(GetValue(TEXT("Contrast")), .75F + style * .1F), GetGraphicsStyleName(style) + TEXT(" 전환 후 세부값 보존"));
		record(_character->_camera->PostProcessSettings.bOverride_ColorGain, TEXT("카메라에 밝기 보정 적용"));
	}
	SelectStyle(2);
	Edit(TEXT("Sharpness"), .5F);
	record(_character->_camera->PostProcessSettings.bOverride_Sharpen && _character->_camera->PostProcessSettings.Sharpen >= .5F, TEXT("선명도 추가가 음수 상속 기본값에도 적용"));
	Edit(TEXT("ToonIntensity"), .31F);
	float toon = 0;
	if (IsValid(_toonDynamic))
	{
		_toonDynamic->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Blend Intensity")), toon);
	}
	record(FMath::IsNearlyEqual(toon, .31F), TEXT("배경 카툰 매개변수 실제 전달"));
	SelectDefaults(true);
	record(GetStyle() == _defaults._style && FMath::IsNearlyEqual(GetValue(TEXT("Brightness")), 1), TEXT("A 선택 시 화면과 수치 기본값 복원"));
	SelectDefaults(false);
	record(GetStyle() == 2 && FMath::IsNearlyEqual(GetValue(TEXT("ToonIntensity")), .31F), TEXT("B 복귀 시 스타일과 세부값 복원"));
	SelectDefaults(true);
	Edit(TEXT("Brightness"), 1.17F);
	record(!IsViewingDefaults() && FMath::IsNearlyEqual(GetValue(TEXT("Brightness")), 1.17F), TEXT("A에서 수정 시 B 자동 전환"));
	SelectStyle(2);
	record(FMath::IsNearlyEqual(GetValue(TEXT("ToonIntensity")), .31F), TEXT("A에서 수정해도 다른 스타일 B 값 보존"));
	ResetCandidate();
	record(!IsViewingDefaults() && FMath::IsNearlyEqual(GetValue(TEXT("Brightness")), 1), TEXT("B 전체 초기화"));
	Undo();
	record(GetStyle() == 2 && FMath::IsNearlyEqual(GetValue(TEXT("ToonIntensity")), .31F), TEXT("초기화 되돌리기"));
	auto const directory = FPaths::ProjectSavedDir() / TEXT("GraphicsVerification");
	IFileManager::Get().MakeDirectory(*directory, true);
	auto const path = directory / TEXT("RoundTrip.json");
	record(ExportPreset(path, error), TEXT("네 스타일 JSON 내보내기"));
	Edit(TEXT("ToonIntensity"), .72F);
	record(ImportPreset(path, error) && FMath::IsNearlyEqual(GetValue(TEXT("ToonIntensity")), .31F), TEXT("JSON 불러오기 후 B 적용"));
	Undo();
	record(FMath::IsNearlyEqual(GetValue(TEXT("ToonIntensity")), .72F), TEXT("불러오기 되돌리기"));
	auto invalid = _candidate;
	invalid._styles[0]._values.Remove(TEXT("Brightness"));
	record(!Validate(invalid, error), TEXT("누락된 항목 거부"));
	invalid = _candidate;
	invalid._styles[0]._values.Add(TEXT("Unknown"), 1);
	record(!Validate(invalid, error), TEXT("지원하지 않는 항목 거부"));
	invalid = _candidate;
	invalid._styles[0]._values[TEXT("Brightness")] = 99;
	record(!Validate(invalid, error), TEXT("범위 밖 값 거부"));
	invalid = _candidate;
	invalid._styles[0]._values[TEXT("Watercolor")] = .5F;
	record(!Validate(invalid, error), TEXT("잘못된 선택값 거부"));
	FFileHelper::SaveStringToFile(TEXT("{\"format\":\"MMO.CameraSettings\"}"), *path);
	auto const before = GetValue(TEXT("ToonIntensity"));
	record(!ImportPreset(path, error) && GetValue(TEXT("ToonIntensity")) == before, TEXT("다른 종류 파일 거부와 현재값 보존"));
	SelectStyle(0);
	record(!IsSupported(TEXT("CharacterSaturation")), TEXT("원본 스타일의 전용 셰이더 항목 비활성화"));
	Edit(TEXT("PcMode"), 2);
	record(IsSupported(TEXT("CharacterSaturation")) && !_materials.IsEmpty() && GetStyle() == 0, TEXT("원본에서 PC 카툰만 활성화"));
	Edit(TEXT("CharacterSaturation"), .77F);
	Edit(TEXT("BackgroundEnabled"), 0);
	record(GetValue(TEXT("CharacterSaturation")) == .77F && !IsSupported(TEXT("ToonIntensity")), TEXT("PC 조정값과 배경 효과 끄기 독립"));
	record(SaveUserPreset(TEXT("검증 사용자 프리셋"), false, error) && IsUserPreset() && GetPresetNames().Last() == TEXT("검증 사용자 프리셋"), TEXT("이름 있는 사용자 프리셋 저장과 목록 추가"));
	Edit(TEXT("Brightness"), 1.22F);
	record(IsModified() && _candidate._userPresets.Last()._settings._values[TEXT("Brightness")] != 1.22F, TEXT("사용자 프리셋 편집이 저장본을 즉시 덮어쓰지 않음"));
	auto const userIndex = _candidate._selectedUser;
	SelectStyle(1);
	SelectUserPreset(userIndex);
	record(GetValue(TEXT("Brightness")) == 1.22F && IsModified(), TEXT("사용자 프리셋을 왕복해도 편집 중인 값 유지"));
	record(SaveUserPreset(TEXT("검증 사용자 프리셋"), true, error) && !IsModified(), TEXT("선택한 사용자 프리셋 덮어쓰기"));
	record(!SaveUserPreset(TEXT("검증 사용자 프리셋"), false, error), TEXT("중복 이름으로 새 저장 거부"));
	record(RenameUserPreset(TEXT("이름 변경 검증"), error) && GetPresetNames().Last() == TEXT("이름 변경 검증"), TEXT("사용자 프리셋 이름 변경"));
	auto const customPath = directory / TEXT("UserPresets.json");
	record(ExportPreset(customPath, error), TEXT("사용자 프리셋과 작업값 내보내기"));
	FGraphicsReviewState reloaded;
	record(Load(customPath, reloaded, error) && reloaded._selectedUser == _candidate._selectedUser && reloaded._userWorking._values.OrderIndependentCompareEqual(ActiveValues()._values) && reloaded._userPresets.Last()._name == TEXT("이름 변경 검증"), TEXT("재실행용 저장 형식으로 사용자 프리셋 복원"));
	DeleteUserPreset();
	record(!IsUserPreset() && GetValue(TEXT("Brightness")) == 1.22F, TEXT("삭제 후 현재 화면 유지"));
	Undo();
	record(IsUserPreset() && GetPresetNames().Last() == TEXT("이름 변경 검증"), TEXT("사용자 프리셋 삭제 되돌리기"));
	ResetCandidate();
	record(!_candidate._userPresets.IsEmpty(), TEXT("B 초기화가 사용자 프리셋 목록 보존"));
	// 이전 파일의 배율을 실제 수치로 펼치되 사용자 프리셋도 함께 보존한다.
	auto const legacy = MakeShared<FJsonObject>();
	legacy->SetStringField(TEXT("format"), TEXT("MMO.GraphicsSettings"));
	legacy->SetNumberField(TEXT("version"), 1);
	legacy->SetNumberField(TEXT("selectedStyle"), 2);
	TArray<TSharedPtr<FJsonValue>> legacyStyles;
	TArray<FName> const legacyIds = {TEXT("Brightness"), TEXT("Contrast"), TEXT("Saturation"), TEXT("Temperature"), TEXT("Tint"), TEXT("Shadows"), TEXT("Highlights"), TEXT("ToonIntensity"), TEXT("CharacterBrightness"), TEXT("CharacterSaturation"), TEXT("Threshold"), TEXT("Softness"), TEXT("RimStrength"), TEXT("RimPower"), TEXT("Bloom"), TEXT("Grain"), TEXT("Sharpness"), TEXT("Vignette"), TEXT("Watercolor")};
	for (int32 index = 0; index < 4; ++index)
	{
		auto const entry = MakeShared<FJsonObject>();
		auto const values = MakeShared<FJsonObject>();
		for (auto const id : legacyIds)
		{
			values->SetNumberField(id.ToString(), id == TEXT("Saturation") || id == TEXT("Contrast") ? 1 : _defaults._styles[index]._values[id]);
		}
		entry->SetObjectField(TEXT("settings"), values);
		legacyStyles.Add(MakeShared<FJsonValueObject>(entry));
	}
	legacy->SetArrayField(TEXT("styles"), legacyStyles);
	auto const writeLegacy = [&]()
	{
		FString json;
		FJsonSerializer::Serialize(legacy, TJsonWriterFactory<>::Create(&json));
		FFileHelper::SaveStringToFile(json, *customPath);
	};
	writeLegacy();
	record(Load(customPath, reloaded, error) && FMath::IsNearlyEqual(reloaded._styles[2]._values[TEXT("Saturation")], 1.04F) && FMath::IsNearlyEqual(reloaded._styles[2]._values[TEXT("Contrast")], .87F) && reloaded._styles[3]._values[TEXT("Foliage")] == 1, TEXT("버전 1의 배율을 실제 채도·대비로 이관"));
	legacy->SetNumberField(TEXT("version"), 2);
	legacy->SetNumberField(TEXT("selectedUser"), -1);
	legacy->SetArrayField(TEXT("userPresets"), {});
	for (int32 index = 0; index < 4; ++index)
	{
		auto const values = legacyStyles[index]->AsObject()->GetObjectField(TEXT("settings"));
		for (auto const id : {TEXT("PcMode"), TEXT("SurfaceMode"), TEXT("BackgroundMode"), TEXT("ColorProfile"), TEXT("TerrainPalette")})
		{
			values->SetNumberField(id, index);
		}
		values->SetNumberField(TEXT("Foliage"), index == 3 ? 1 : 0);
	}
	writeLegacy();
	record(Load(customPath, reloaded, error) && reloaded._styles[2]._values.OrderIndependentCompareEqual(_defaults._styles[2]._values), TEXT("버전 2의 숨겨진 색·배경·지형 수치를 모두 이관"));
	auto const user = MakeShared<FJsonObject>();
	user->SetStringField(TEXT("name"), TEXT("이전 사용자 프리셋"));
	auto const userValues = legacyStyles[2]->AsObject()->GetObjectField(TEXT("settings"));
	userValues->SetNumberField(TEXT("Saturation"), 1.5);
	user->SetObjectField(TEXT("settings"), userValues);
	user->SetObjectField(TEXT("draft"), userValues);
	legacy->SetArrayField(TEXT("userPresets"), {MakeShared<FJsonValueObject>(user)});
	legacy->SetNumberField(TEXT("selectedUser"), 0);
	legacy->SetObjectField(TEXT("userWorking"), userValues);
	writeLegacy();
	record(Load(customPath, reloaded, error) && reloaded._userPresets[0]._name == TEXT("이전 사용자 프리셋") && FMath::IsNearlyEqual(reloaded._userWorking._values[TEXT("Saturation")], 1.56F) && reloaded._userPresets[0]._hasDraft, TEXT("이전 사용자 프리셋 이름·편집값·작업값 이관"));
	record(FMath::IsNearlyEqual(_defaults._styles[2]._values[TEXT("Saturation")], 1.04F) && FMath::IsNearlyEqual(_defaults._styles[2]._values[TEXT("Contrast")], .87F), TEXT("프리셋이 숨겨진 배율 대신 실제 수치를 표시"));
	bool functionalNames = true;
	for (auto const& setting : GetGraphicsSettings())
	{
		functionalNames &= setting._id != TEXT("ColorProfile") && setting._id != TEXT("TerrainPalette") && setting._id != TEXT("BackgroundMode");
		for (auto const& choice : GetGraphicsChoices(setting._id))
		{
			functionalNames &= !choice.Contains(TEXT("젤다")) && !choice.Contains(TEXT("마비노기")) && !choice.Contains(TEXT("트오세"));
		}
	}
	record(functionalNames, TEXT("스타일 이름은 프리셋에만 사용"));
	_candidate = candidate;
	_viewingDefaults = defaults;
	ApplySelection();
	auto const report = MakeShared<FJsonObject>();
	report->SetBoolField(TEXT("passed"), passed);
	report->SetNumberField(TEXT("checks"), results.Num());
	report->SetArrayField(TEXT("results"), results);
	FString json;
	FJsonSerializer::Serialize(report, TJsonWriterFactory<>::Create(&json));
	FFileHelper::SaveStringToFile(json, *(directory / TEXT("Results.json")));
	return passed;
#else
	return true;
#endif
}

void UGraphicsSettingsComponent::PrepareAppearanceComparison(int32 const style, bool const reference)
{
#if !UE_BUILD_SHIPPING
	_candidate = _defaults;
	_candidate._styles[0] = _defaults._styles[style];
	SelectStyle(0);
	if (reference)
	{
		BeforeStyleApplied();
		auto const mode = static_cast<ETestLevelLookStyle>(style);
		_character->ApplySurfaceLook(mode, mode);
		_character->ApplyMainSetLook(mode);
		TGuardValue<bool> const guard(_applying, true);
		AfterStyleApplied();
	}
#endif
}

void UTestLevelHUDWidget::VerifyGraphicsSettings(float const deltaSeconds)
{
#if !UE_BUILD_SHIPPING
	_graphicsCheckElapsed += deltaSeconds;
	if (_graphicsCheckElapsed < (_graphicsCheckStep == 0 ? 8.0F : 1.5F))
	{
		return;
	}
	_graphicsCheckElapsed = 0;
	TObjectPtr<UGraphicsSettingsComponent> const component = GetOwningPlayerPawn()->FindComponentByClass<UGraphicsSettingsComponent>();
	if (!IsValid(_graphicsSettings) || !IsValid(component))
	{
		UE_LOG(LogTemp, Error, TEXT("그래픽 설정 패널을 생성하지 못했습니다."));
		FPlatformMisc::RequestExit(false);
		return;
	}
	auto const directory = FPaths::ProjectSavedDir() / TEXT("GraphicsVerification");
	if (_graphicsCheckStep == 0)
	{
		component->Verify();
		GetGameInstance()->GetSubsystem<UWorldTimeSubsystem>()->SetHour(14);
		ToggleGraphicsSettings();
		component->SelectStyle(2);
		_graphicsSettings->Refresh();
		if (FParse::Param(FCommandLine::Get(), TEXT("CaptureGraphicsDropdown")))
		{
			TObjectPtr<UCameraChoiceBox> const choice = CastChecked<UCameraChoiceBox>(_graphicsSettings->WidgetTree->FindWidget(TEXT("GraphicsStyleChoice")));
			choice->SetListOpen(true);
		}
	}
	else if (_graphicsCheckStep == 1 || _graphicsCheckStep == 3 || _graphicsCheckStep == 5)
	{
		FScreenshotRequest::RequestScreenshot(directory / FString::Printf(TEXT("Panel%d.png"), (_graphicsCheckStep - 1) / 2), true, false);
	}
	else if (_graphicsCheckStep == 2)
	{
		TObjectPtr<UCameraChoiceBox> const choice = CastChecked<UCameraChoiceBox>(_graphicsSettings->WidgetTree->FindWidget(TEXT("GraphicsStyleChoice")));
		choice->SetListOpen(false);
		_graphicsSettings->Execute(TEXT("ToonTab"));
	}
	else if (_graphicsCheckStep == 4)
	{
		_graphicsSettings->Execute(TEXT("EffectTab"));
	}
	else if (_graphicsCheckStep == 6)
	{
		ToggleGraphicsSettings();
	}
	else if (_graphicsCheckStep == 7)
	{
		FScreenshotRequest::RequestScreenshot(directory / TEXT("ScreenBefore.png"), false, false);
	}
	else if (_graphicsCheckStep == 8)
	{
		component->Edit(TEXT("Brightness"), 1.3F);
		component->Edit(TEXT("Contrast"), 1.2F);
		component->Edit(TEXT("Saturation"), .6F);
	}
	else if (_graphicsCheckStep == 9)
	{
		FScreenshotRequest::RequestScreenshot(directory / TEXT("ScreenAfter.png"), false, false);
	}
	else if (FParse::Param(FCommandLine::Get(), TEXT("CaptureGraphicsCompatibility")) && _graphicsCheckStep >= 10 && _graphicsCheckStep < 26)
	{
		auto const phase = _graphicsCheckStep - 10;
		if (phase % 2 == 0)
		{
			GetGameInstance()->GetSubsystem<UWorldTimeSubsystem>()->SetPaused(true);
			component->PrepareAppearanceComparison(phase / 4, phase % 4 == 0);
		}
		else
		{
			FScreenshotRequest::RequestScreenshot(directory / FString::Printf(TEXT("Appearance%d_%s.png"), phase / 4, phase % 4 == 1 ? TEXT("Before") : TEXT("After")), false, false);
		}
	}
	else if (FParse::Param(FCommandLine::Get(), TEXT("CaptureGraphicsCompatibility")) && _graphicsCheckStep == 26)
	{
		ToggleGraphicsSettings();
		_graphicsSettings->Execute(TEXT("SavePreset"));
	}
	else if (FParse::Param(FCommandLine::Get(), TEXT("CaptureGraphicsCompatibility")) && _graphicsCheckStep == 27)
	{
		FScreenshotRequest::RequestScreenshot(directory / TEXT("PresetPopup.png"), true, false);
	}
	else if (FParse::Param(FCommandLine::Get(), TEXT("CaptureGraphicsCompatibility")) && _graphicsCheckStep == 28)
	{
		TObjectPtr<UEditableTextBox> const name = CastChecked<UEditableTextBox>(_graphicsSettings->WidgetTree->FindWidget(TEXT("GraphicsPresetName")));
		TArray<TSharedPtr<FJsonValue>> results;
		bool passed = true;
		auto const record = [&](bool const success, FString const& label)
		{
			passed &= success;
			auto const result = MakeShared<FJsonObject>();
			result->SetStringField(TEXT("label"), label);
			result->SetBoolField(TEXT("passed"), success);
			results.Add(MakeShared<FJsonValueObject>(result));
		};
		name->SetText(FText::FromString(TEXT("기획 검증 프리셋")));
		record(IsValid(Cast<UCheckBox>(_graphicsSettings->WidgetTree->FindWidget(TEXT("WatercolorToggle")))) && IsValid(Cast<USlider>(_graphicsSettings->WidgetTree->FindWidget(TEXT("RimPowerSlider")))), TEXT("수채화 선택과 테두리 집중도에 맞는 입력 형식 유지"));
		_graphicsSettings->Execute(TEXT("PopupAccept"));
		record(component->IsUserPreset() && component->GetPresetNames().Last() == TEXT("기획 검증 프리셋"), TEXT("이름 입력 팝업으로 저장"));
		TObjectPtr<UCameraChoiceBox> const choice = CastChecked<UCameraChoiceBox>(_graphicsSettings->WidgetTree->FindWidget(TEXT("GraphicsStyleChoice")));
		record(choice->GetOptionCount() == component->GetPresetNames().Num() && choice->GetSelectedIndex() == component->GetSelectedPreset(), TEXT("저장 직후 드롭다운 추가와 선택"));
		_graphicsSettings->Edit(TEXT("Brightness"), 1.19F);
		_graphicsSettings->Execute(TEXT("OverwritePreset"));
		_graphicsSettings->Execute(TEXT("PopupAccept"));
		record(!component->IsModified(), TEXT("덮어쓰기 팝업으로 저장본 갱신"));
		_graphicsSettings->Execute(TEXT("RenamePreset"));
		name->SetText(FText::FromString(TEXT("이름 변경한 기획 프리셋")));
		_graphicsSettings->Execute(TEXT("PopupAccept"));
		record(choice->GetSelectedOption() == TEXT("이름 변경한 기획 프리셋"), TEXT("이름 변경 팝업과 드롭다운 동기화"));
		_graphicsSettings->Execute(TEXT("DeletePreset"));
		_graphicsSettings->Execute(TEXT("PopupAccept"));
		record(!component->IsUserPreset(), TEXT("삭제 팝업으로 목록 제거"));
		_graphicsSettings->Execute(TEXT("Undo"));
		record(component->IsUserPreset(), TEXT("삭제 되돌리기 후 드롭다운 복원"));
		_graphicsSettings->Execute(TEXT("SavePreset"));
		name->SetText(FText::FromString(TEXT("이름 변경한 기획 프리셋")));
		_graphicsSettings->Execute(TEXT("PopupAccept"));
		record(component->GetPresetNames().Num() == 5, TEXT("중복 이름 입력 시 목록 보존"));
		_graphicsSettings->Execute(TEXT("PopupCancel"));
		record(!GameplayInput::IsEditingText(), TEXT("팝업 종료 후 텍스트 입력 포커스 해제"));
		auto const report = MakeShared<FJsonObject>();
		report->SetBoolField(TEXT("passed"), passed);
		report->SetNumberField(TEXT("checks"), results.Num());
		report->SetArrayField(TEXT("results"), results);
		FString json;
		FJsonSerializer::Serialize(report, TJsonWriterFactory<>::Create(&json));
		FFileHelper::SaveStringToFile(json, *(directory / TEXT("PresetUIResults.json")));
		choice->SetListOpen(true);
	}
	else if (FParse::Param(FCommandLine::Get(), TEXT("CaptureGraphicsCompatibility")) && _graphicsCheckStep == 29)
	{
		FScreenshotRequest::RequestScreenshot(directory / TEXT("UserPresetDropdown.png"), true, false);
	}
	else if (FParse::Param(FCommandLine::Get(), TEXT("CaptureGraphicsCompatibility")) && _graphicsCheckStep >= 30 && _graphicsCheckStep < 36)
	{
		auto const page = (_graphicsCheckStep - 30) / 2;
		if (_graphicsCheckStep % 2 == 0)
		{
			TObjectPtr<UCameraChoiceBox> const choice = CastChecked<UCameraChoiceBox>(_graphicsSettings->WidgetTree->FindWidget(TEXT("GraphicsStyleChoice")));
			choice->SetListOpen(false);
			_graphicsSettings->Execute(page == 0 ? TEXT("ColorTab") : page == 1 ? TEXT("ToonTab") : TEXT("EffectTab"));
			TObjectPtr<UWidgetSwitcher> const pages = CastChecked<UWidgetSwitcher>(_graphicsSettings->WidgetTree->FindWidget(TEXT("GraphicsPages")));
			CastChecked<UScrollBox>(pages->GetActiveWidget())->ScrollToEnd();
		}
		else
		{
			FScreenshotRequest::RequestScreenshot(directory / FString::Printf(TEXT("Values%d.png"), page), true, false);
		}
	}
	else
	{
		FPlatformMisc::RequestExit(false);
	}
	++_graphicsCheckStep;
#endif
}
