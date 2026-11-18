#include "GraphicsSettingsComponent.h"
#include "GraphicsSetting.h"
#include "GraphicsSettingsParameters.h"
#include "TestLevelCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/MeshComponent.h"
#include "Engine/PostProcessVolume.h"
#include "LandscapeProxy.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

UGraphicsSettingsComponent::UGraphicsSettingsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UGraphicsSettingsComponent::InitializeForCharacter(ATestLevelCharacter& character)
{
	_character = &character;
	_verification = FParse::Param(FCommandLine::Get(), TEXT("VerifyGraphicsSettings")) || FParse::Param(FCommandLine::Get(), TEXT("VerifyPresetCycle"));
	_baseSharpness = UKismetSystemLibrary::GetConsoleVariableFloatValue(TEXT("r.Tonemapper.Sharpen"));
	_defaults._style = static_cast<int32>(character.GetLookStyle());
	_defaults._styles.SetNum(4);
	for (int32 style = 0; style < 4; ++style)
	{
		auto& values = _defaults._styles[style]._values;
		for (auto const& setting : GetGraphicsSettings())
		{
			values.Add(setting._id, setting._default);
		}
		values[TEXT("Grain")] = style == 3 ? 0.08F : 0;
		values[TEXT("Watercolor")] = style == 3 ? 1 : 0;
		for (auto const id : {TEXT("PcMode"), TEXT("SurfaceMode")})
		{
			values[id] = style;
		}
		values[TEXT("Foliage")] = style == 3 ? 1 : 0;
		TObjectPtr<UMaterialInterface> const toon = style == 0 ? character._mainSetOriginalToon : style == 1 ? character._mainSetZeldaToon : style == 2 ? character._mainSetMabinogiToon : character._mainSetTreeOfSaviorToon;
		if (IsValid(toon))
		{
			toon->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Blend Intensity")), values[TEXT("ToonIntensity")]);
		}
		if (style != 0)
		{
			auto const prefix = style == 1 ? TEXT("MI_Cel_") : style == 2 ? TEXT("MI_Mabinogi_Cel_") : TEXT("MI_TreeOfSavior_Cel_");
			TObjectPtr<UMaterialInterface> const material = LoadObject<UMaterialInterface>(nullptr, *(FString(TEXT("/Game/Ported/TestLevel/StylizedLook/")) + prefix + TEXT("M_SeoyoonSurface")));
			for (auto const& pair : TArray<TPair<FName, FName>>{{TEXT("CharacterBrightness"), TEXT("Brightness")}, {TEXT("CharacterSaturation"), TEXT("Saturation")}, {TEXT("Threshold"), TEXT("Threshold")}, {TEXT("Softness"), TEXT("Softness")}, {TEXT("RimStrength"), TEXT("RimStrength")}, {TEXT("RimPower"), TEXT("RimPower")}})
			{
				if (IsValid(material))
				{
					material->GetScalarParameterValue(FHashedMaterialParameterInfo(pair.Value), values[pair.Key]);
				}
			}
		}
		ExpandDefaultValues(style, values);
	}
	_candidate = _defaults;
	_ready = true;
	AfterStyleApplied();
	if (!_verification)
	{
		FGraphicsReviewState saved;
		FString error;
		if (Load(FPaths::ProjectSavedDir() / TEXT("GraphicsPresets/LastSession.json"), saved, error))
		{
			_candidate = MoveTemp(saved);
			ApplySelection();
		}
	}
}

FGraphicsReviewState const& UGraphicsSettingsComponent::Active() const
{
	return _viewingDefaults ? _defaults : _candidate;
}

int32 UGraphicsSettingsComponent::GetStyle() const
{
	return Active()._style;
}

float UGraphicsSettingsComponent::GetValue(FName const id) const
{
	return ActiveValues()._values.FindRef(id);
}

FGraphicsStyleValues const& UGraphicsSettingsComponent::ActiveValues() const
{
	auto const& state = Active();
	return state._userPresets.IsValidIndex(state._selectedUser) ? state._userWorking : state._styles[state._style];
}

void UGraphicsSettingsComponent::BeginEdit()
{
	if (_viewingDefaults)
	{
		_candidate._style = _defaults._style;
		_candidate._selectedUser = INDEX_NONE;
		_candidate._styles[_candidate._style] = _defaults._styles[_candidate._style];
		_viewingDefaults = false;
	}
}

TArray<FString> UGraphicsSettingsComponent::GetPresetNames() const
{
	TArray<FString> names;
	for (int32 index = 0; index < 4; ++index)
	{
		names.Add(GetGraphicsStyleName(index));
	}
	for (auto const& preset : _candidate._userPresets)
	{
		names.Add(preset._name);
	}
	return names;
}

int32 UGraphicsSettingsComponent::GetSelectedPreset() const
{
	return IsUserPreset() ? 4 + Active()._selectedUser : GetStyle();
}

bool UGraphicsSettingsComponent::IsUserPreset() const
{
	return Active()._userPresets.IsValidIndex(Active()._selectedUser);
}

bool UGraphicsSettingsComponent::IsModified() const
{
	return !ActiveValues()._values.OrderIndependentCompareEqual(IsUserPreset() ? Active()._userPresets[Active()._selectedUser]._settings._values : _defaults._styles[GetStyle()]._values);
}

void UGraphicsSettingsComponent::SelectUserPreset(int32 const index)
{
	if (_candidate._userPresets.IsValidIndex(index))
	{
		RememberUserDraft();
		_candidate._selectedUser = index;
		auto const& preset = _candidate._userPresets[index];
		_candidate._userWorking = preset._hasDraft ? preset._draft : preset._settings;
		_viewingDefaults = false;
		ApplySelection();
	}
}

void UGraphicsSettingsComponent::RememberUserDraft()
{
	if (_candidate._userPresets.IsValidIndex(_candidate._selectedUser))
	{
		auto& preset = _candidate._userPresets[_candidate._selectedUser];
		preset._draft = _candidate._userWorking;
		preset._hasDraft = true;
	}
}

bool UGraphicsSettingsComponent::SaveUserPreset(FString const& name, bool const overwrite, FString& error)
{
	auto const trimmed = name.TrimStartAndEnd();
	if (trimmed.IsEmpty() || trimmed.Len() > 40 || trimmed.Contains(TEXT("\n")) || trimmed.Contains(TEXT("\r")))
	{
		error = TEXT("이름은 줄바꿈 없이 1~40자로 입력해 주세요.");
		return false;
	}
	for (int32 index = 0; index < 4; ++index)
	{
		if (trimmed.Equals(GetGraphicsStyleName(index), ESearchCase::IgnoreCase))
		{
			error = TEXT("기본 제공 프리셋과 다른 이름을 입력해 주세요.");
			return false;
		}
	}
	auto const existing = _candidate._userPresets.IndexOfByPredicate([&](auto const& preset) { return preset._name.Equals(trimmed, ESearchCase::IgnoreCase); });
	if (existing != INDEX_NONE && !overwrite)
	{
		error = TEXT("같은 이름이 있습니다. 다른 이름을 입력하거나 덮어쓰기를 사용해 주세요.");
		return false;
	}
	if (existing == INDEX_NONE && _candidate._userPresets.Num() >= 32)
	{
		error = TEXT("사용자 프리셋은 최대 32개까지 저장할 수 있습니다.");
		return false;
	}
	auto const settings = ActiveValues();
	_undo = _candidate;
	_undoDefaults = _viewingDefaults;
	_hasUndo = true;
	RememberUserDraft();
	_viewingDefaults = false;
	auto const index = existing == INDEX_NONE ? _candidate._userPresets.Add({trimmed, settings}) : existing;
	_candidate._userPresets[index]._settings = settings;
	_candidate._userPresets[index]._hasDraft = false;
	_candidate._selectedUser = index;
	_candidate._userWorking = settings;
	if (!WriteSession(error))
	{
		_candidate = _undo;
		_viewingDefaults = _undoDefaults;
		return false;
	}
	error.Reset();
	_character->UpdateLookStyleIndicator();
	return true;
}

bool UGraphicsSettingsComponent::RenameUserPreset(FString const& name, FString& error)
{
	if (!IsUserPreset())
	{
		error = TEXT("이름을 바꿀 사용자 프리셋을 선택해 주세요.");
		return false;
	}
	auto proposed = _candidate;
	proposed._userPresets[proposed._selectedUser]._name = name.TrimStartAndEnd();
	if (!Validate(proposed, error))
	{
		return false;
	}
	_undo = _candidate;
	_undoDefaults = false;
	_hasUndo = true;
	_candidate = MoveTemp(proposed);
	if (!WriteSession(error))
	{
		_candidate = _undo;
		return false;
	}
	_character->UpdateLookStyleIndicator();
	return true;
}

void UGraphicsSettingsComponent::DeleteUserPreset()
{
	if (IsUserPreset())
	{
		_undo = _candidate;
		_undoDefaults = false;
		_hasUndo = true;
		_candidate._styles[_candidate._style] = ActiveValues();
		_candidate._userPresets.RemoveAt(_candidate._selectedUser);
		_candidate._selectedUser = INDEX_NONE;
		SaveSession();
		_character->UpdateLookStyleIndicator();
	}
}

bool UGraphicsSettingsComponent::IsSupported(FName const id) const
{
	for (auto const& setting : GetGraphicsSettings())
	{
		if (setting._id == id && setting._character)
		{
			return GetValue(TEXT("PcMode")) != 0;
		}
	}
	if (id == TEXT("ToonIntensity") || id.ToString().StartsWith(TEXT("Background")))
	{
		return IsValid(_character) && IsValid(_character->_mainSetPostProcess) && (id == TEXT("BackgroundEnabled") || GetValue(TEXT("BackgroundEnabled")) > .5F);
	}
	if (id == TEXT("Watercolor"))
	{
		return IsValid(_character) && IsValid(_character->_mainSetLandscape) && IsValid(_character->_mainSetToSGrassTexture) && IsValid(_character->_mainSetToSDirtTexture);
	}
	if (id == TEXT("Foliage"))
	{
		return IsValid(_character) && IsValid(_character->_mainSetPostProcess);
	}
	if (id.ToString().StartsWith(TEXT("Grass")) || id.ToString().StartsWith(TEXT("Dirt")))
	{
		return IsValid(_character) && IsValid(_character->_mainSetLandscape) && (id.ToString().StartsWith(TEXT("Grass")) ? _character->_mainSetHasGrassTint : _character->_mainSetHasDirtTint);
	}
	if (id == TEXT("SurfaceMode") && _character->_celBindingsInitialized)
	{
		return _character->_celBindings.ContainsByPredicate([&](auto const& binding) { return IsValid(binding._mesh) && binding._mesh->GetOwner() != _character; });
	}
	return true;
}

void UGraphicsSettingsComponent::BeforeStyleApplied()
{
	if (!_ready)
	{
		return;
	}
	for (auto const& binding : _materials)
	{
		if (IsValid(binding._mesh) && binding._mesh->GetMaterial(binding._slot) == binding._dynamic)
		{
			binding._mesh->SetMaterial(binding._slot, binding._base);
		}
	}
	_materials.Reset();
	if (IsValid(_character->_mainSetPostProcess) && IsValid(_toonDynamic))
	{
		auto& blendables = _character->_mainSetPostProcess->Settings.WeightedBlendables.Array;
		if (blendables.IsValidIndex(_character->_mainSetToonIndex) && blendables[_character->_mainSetToonIndex].Object == _toonDynamic)
		{
			blendables[_character->_mainSetToonIndex].Object = _toonBase;
		}
	}
	_toonDynamic = nullptr;
	_toonBase = nullptr;
}

void UGraphicsSettingsComponent::AfterStyleApplied()
{
	if (!_ready)
	{
		return;
	}
	if (!_applying)
	{
		_viewingDefaults = false;
		_candidate._style = static_cast<int32>(_character->GetLookStyle());
	}
	_baseCamera = _character->_camera->PostProcessSettings;
	_baseCameraWeight = _character->_camera->PostProcessBlendWeight;
	ApplyAdjustments();
}

void UGraphicsSettingsComponent::ApplySelection()
{
	if (!_ready)
	{
		return;
	}
	TGuardValue<bool> const guard(_applying, true);
	BeforeStyleApplied();
	_character->_lookStyle = static_cast<ETestLevelLookStyle>(GetStyle());
	_character->ApplySurfaceLook(static_cast<ETestLevelLookStyle>(static_cast<int32>(GetValue(TEXT("PcMode")))), static_cast<ETestLevelLookStyle>(static_cast<int32>(GetValue(TEXT("SurfaceMode")))));
	_character->ApplyMainSetOptions(GetValue(TEXT("Foliage")) > .5F);
	AfterStyleApplied();
	_character->UpdateLookStyleIndicator();
}

void UGraphicsSettingsComponent::SelectStyle(int32 const style)
{
	if (!_ready || style < 0 || style >= 4)
	{
		return;
	}
	_candidate._style = style;
	RememberUserDraft();
	_candidate._selectedUser = INDEX_NONE;
	_viewingDefaults = false;
	ApplySelection();
}

void UGraphicsSettingsComponent::SelectDefaults(bool const defaults)
{
	_viewingDefaults = defaults;
	ApplySelection();
}

void UGraphicsSettingsComponent::SelectNextPreset()
{
    if (!_ready)
    {
        return;
    }
    auto const count=GetPresetNames().Num();
    auto const next=(GetSelectedPreset()+1)%count;
    if (next<4)
    {
        SelectStyle(next);
    }
    else
    {
        SelectUserPreset(next-4);
    }
}

void UGraphicsSettingsComponent::Edit(FName const id, float const value)
{
	if (!_ready || !FMath::IsFinite(value) || !IsSupported(id))
	{
		return;
	}
	for (auto const& setting : GetGraphicsSettings())
	{
		if (setting._id != id)
		{
			continue;
		}
		auto const discrete = setting._step == 1;
		auto const clamped = discrete ? FMath::RoundToFloat(FMath::Clamp(value, setting._minimum, setting._maximum)) : FMath::Clamp(value, setting._minimum, setting._maximum);
		if (FMath::IsNearlyEqual(GetValue(id), clamped))
		{
			return;
		}
		BeginEdit();
		auto& values = _candidate._userPresets.IsValidIndex(_candidate._selectedUser) ? _candidate._userWorking._values : _candidate._styles[_candidate._style]._values;
		values[id] = clamped;
		if (id == TEXT("BackgroundMin"))
		{
			values[id] = FMath::Min(values[id], values[TEXT("BackgroundMax")] - .001F);
		}
		if (id == TEXT("BackgroundMax"))
		{
			values[id] = FMath::Max(values[id], values[TEXT("BackgroundMin")] + .001F);
		}
		if (id == TEXT("Saturation") || id == TEXT("Contrast") || id == TEXT("Brightness") || id == TEXT("Shadows") || id == TEXT("Highlights") || id == TEXT("Temperature") || id == TEXT("Tint") || id.ToString().StartsWith(TEXT("Gain")) || id.ToString().StartsWith(TEXT("Shadow")) || id.ToString().StartsWith(TEXT("Highlight")))
		{
			values[TEXT("ColorCorrection")] = 1;
		}
		if (!GetGraphicsChoices(id).IsEmpty() || id == TEXT("Foliage"))
		{
			ApplySelection();
		}
		else
		{
			ApplyAdjustments();
		}
		return;
	}
}

void UGraphicsSettingsComponent::ResetCandidate()
{
	_undo = _candidate;
	_undoDefaults = _viewingDefaults;
	_hasUndo = true;
	auto const presets = _candidate._userPresets;
	_candidate = _defaults;
	_candidate._userPresets = presets;
	_viewingDefaults = false;
	ApplySelection();
}

void UGraphicsSettingsComponent::Undo()
{
	if (_hasUndo)
	{
		_candidate = _undo;
		_viewingDefaults = _undoDefaults;
		_hasUndo = false;
		ApplySelection();
	}
}

void UGraphicsSettingsComponent::ApplyAdjustments()
{
	if (!_ready)
	{
		return;
	}
	auto& camera = *_character->_camera;
	camera.PostProcessSettings = _baseCamera;
	camera.PostProcessBlendWeight = _baseCameraWeight;
	auto& settings = camera.PostProcessSettings;
	bool changed = false;
	if (GetValue(TEXT("ColorCorrection")) > .5F)
	{
		auto const& values = ActiveValues()._values;
		auto const saturation = FVector4(GetValue(TEXT("Saturation")), GetValue(TEXT("Saturation")), GetValue(TEXT("Saturation")), 1);
		auto const contrast = FVector4(GetValue(TEXT("Contrast")), GetValue(TEXT("Contrast")), GetValue(TEXT("Contrast")), 1);
		auto const vector = [&](FName const prefix, FName const scale)
		{
			auto const color = GraphicsParameters::ReadColor(values, prefix) * GetValue(scale);
			return FVector4(color.R, color.G, color.B, 1);
		};
		auto const gain = vector(TEXT("Gain"), TEXT("Brightness"));
		auto const shadows = vector(TEXT("Shadow"), TEXT("Shadows"));
		auto const highlights = vector(TEXT("Highlight"), TEXT("Highlights"));
		settings.bOverride_ColorSaturation |= saturation != _baseCamera.ColorSaturation;
		settings.bOverride_ColorContrast |= contrast != _baseCamera.ColorContrast;
		settings.bOverride_ColorGain |= gain != _baseCamera.ColorGain;
		settings.bOverride_ColorGainShadows |= shadows != _baseCamera.ColorGainShadows;
		settings.bOverride_ColorGainHighlights |= highlights != _baseCamera.ColorGainHighlights;
		settings.ColorSaturation = saturation;
		settings.ColorContrast = contrast;
		settings.ColorGain = gain;
		settings.ColorGainShadows = shadows;
		settings.ColorGainHighlights = highlights;
		if (!FMath::IsNearlyZero(GetValue(TEXT("Temperature"))) || !FMath::IsNearlyZero(GetValue(TEXT("Tint"))))
		{
			settings.bOverride_WhiteTemp = true;
			settings.bOverride_WhiteTint = true;
			settings.WhiteTemp += GetValue(TEXT("Temperature"));
			settings.WhiteTint += GetValue(TEXT("Tint"));
		}
		changed = settings.bOverride_ColorSaturation || settings.bOverride_ColorContrast || settings.bOverride_ColorGain || settings.bOverride_ColorGainShadows || settings.bOverride_ColorGainHighlights || settings.bOverride_WhiteTemp || settings.bOverride_WhiteTint;
	}
	if (!FMath::IsNearlyEqual(GetValue(TEXT("Bloom")), 1.0F))
	{
		settings.bOverride_BloomIntensity = true;
		settings.BloomIntensity *= GetValue(TEXT("Bloom"));
		changed = true;
	}
	if (!FMath::IsNearlyEqual(GetValue(TEXT("Grain")), 0.0F))
	{
		settings.bOverride_FilmGrainIntensity = true;
		settings.FilmGrainIntensity = GetValue(TEXT("Grain"));
		changed = true;
	}
	if (!FMath::IsNearlyEqual(GetValue(TEXT("Vignette")), _baseCamera.VignetteIntensity))
	{
		settings.bOverride_VignetteIntensity = true;
		settings.VignetteIntensity = GetValue(TEXT("Vignette"));
		changed = true;
	}
	auto const sharpness = GetValue(TEXT("Sharpness"));
	if (sharpness > 0)
	{
		settings.bOverride_Sharpen = true;
		settings.Sharpen = FMath::Max(0.0F, _baseSharpness >= 0 ? _baseSharpness : _baseCamera.Sharpen) + sharpness;
		changed = true;
	}
	if (changed)
	{
		camera.PostProcessBlendWeight = 1;
	}
	// 음수 기본값은 상속 표시이므로 추가 강도에 직접 더하지 않는다.
	UKismetSystemLibrary::ExecuteConsoleCommand(this, FString::Printf(TEXT("r.Tonemapper.Sharpen %.3f"), sharpness > 0 ? -1.0F : _baseSharpness));
	if (GetValue(TEXT("PcMode")) != 0 && _materials.IsEmpty())
	{
		for (auto const& binding : _character->_celBindings)
		{
			if (!IsValid(binding._mesh) || binding._mesh->GetOwner() != _character)
			{
				continue;
			}
			FGraphicsMaterialBinding entry;
			entry._mesh = binding._mesh;
			entry._slot = binding._slot;
			entry._base = binding._mesh->GetMaterial(binding._slot);
			entry._dynamic = UMaterialInstanceDynamic::Create(entry._base, this);
			entry._mesh->SetMaterial(entry._slot, entry._dynamic);
			_materials.Add(entry);
		}
	}
	for (auto const& binding : _materials)
	{
		for (auto const& pair : GraphicsParameters::CharacterColors())
		{
			binding._dynamic->SetVectorParameterValue(pair.Value, GraphicsParameters::ReadColor(ActiveValues()._values, pair.Key));
		}
	}
	for (auto const& binding : _materials)
	{
		for (auto const& pair : TArray<TPair<FName, FName>>{{TEXT("CharacterBrightness"), TEXT("Brightness")}, {TEXT("CharacterSaturation"), TEXT("Saturation")}, {TEXT("Threshold"), TEXT("Threshold")}, {TEXT("Softness"), TEXT("Softness")}, {TEXT("RimStrength"), TEXT("RimStrength")}, {TEXT("RimPower"), TEXT("RimPower")}})
		{
			binding._dynamic->SetScalarParameterValue(pair.Value, GetValue(pair.Key));
		}
	}
	if (IsValid(_character->_mainSetPostProcess))
	{
		auto& blendables = _character->_mainSetPostProcess->Settings.WeightedBlendables.Array;
		if (blendables.IsValidIndex(_character->_mainSetToonIndex))
		{
			if (!IsValid(_toonDynamic))
			{
				_toonBase = Cast<UMaterialInterface>(blendables[_character->_mainSetToonIndex].Object);
				if (IsValid(_toonBase))
				{
					_toonDynamic = UMaterialInstanceDynamic::Create(_toonBase, this);
					blendables[_character->_mainSetToonIndex].Object = _toonDynamic;
				}
			}
			if (IsValid(_toonDynamic))
			{
				for (auto const& pair : GraphicsParameters::BackgroundScalars())
				{
					_toonDynamic->SetScalarParameterValue(pair.Value, GetValue(pair.Key));
				}
				for (auto const& pair : GraphicsParameters::BackgroundColors())
				{
					_toonDynamic->SetVectorParameterValue(pair.Value, GraphicsParameters::ReadColor(ActiveValues()._values, pair.Key, 0));
				}
				_toonDynamic->SetScalarParameterValue(TEXT("Blend Intensity"), GetValue(TEXT("BackgroundEnabled")) > .5F ? GetValue(TEXT("ToonIntensity")) : 0);
			}
		}
	}
	if (IsValid(_character->_mainSetLandscape))
	{
		if (_character->_mainSetHasGrassTint)
		{
			_character->_mainSetLandscape->SetLandscapeMaterialVectorParameterValue(TEXT("L2 Albedo Tint"), GraphicsParameters::ReadColor(ActiveValues()._values, TEXT("Grass"), _character->_mainSetOriginalGrassTint.A));
		}
		if (_character->_mainSetHasDirtTint)
		{
			_character->_mainSetLandscape->SetLandscapeMaterialVectorParameterValue(TEXT("L1 Albedo Tint"), GraphicsParameters::ReadColor(ActiveValues()._values, TEXT("Dirt"), _character->_mainSetOriginalDirtTint.A));
		}
	}
	if (IsSupported(TEXT("Watercolor")))
	{
		auto const watercolor = GetValue(TEXT("Watercolor")) > 0.5F;
		_character->_mainSetLandscape->SetLandscapeMaterialTextureParameterValue(TEXT("L2 Albedo"), watercolor ? _character->_mainSetToSGrassTexture : _character->_mainSetOriginalGrassTexture);
		_character->_mainSetLandscape->SetLandscapeMaterialTextureParameterValue(TEXT("L1 Albedo"), watercolor ? _character->_mainSetToSDirtTexture : _character->_mainSetOriginalDirtTexture);
	}
	_character->UpdateLookStyleIndicator();
}

void UGraphicsSettingsComponent::SaveSession() const
{
	FString error;
	if (!WriteSession(error))
	{
		UE_LOG(LogTemp, Warning, TEXT("그래픽 설정 저장 실패: %s"), *error);
	}
}

bool UGraphicsSettingsComponent::WriteSession(FString& error) const
{
	if (_ready && !_verification)
	{
		auto const directory = FPaths::ProjectSavedDir() / TEXT("GraphicsPresets");
		IFileManager::Get().MakeDirectory(*directory, true);
		auto const path = directory / TEXT("LastSession.json");
		auto const temporary = path + TEXT(".tmp");
		if (!Save(temporary, _candidate, error) || !IFileManager::Get().Move(*path, *temporary, true, false, false, true))
		{
			if (error.IsEmpty())
			{
				error = TEXT("설정 파일을 교체하지 못했습니다. 저장 위치의 권한을 확인해 주세요.");
			}
			return false;
		}
	}
	return true;
}

void UGraphicsSettingsComponent::EndPlay(EEndPlayReason::Type const reason)
{
	SaveSession();
	UKismetSystemLibrary::ExecuteConsoleCommand(this, FString::Printf(TEXT("r.Tonemapper.Sharpen %.3f"), _baseSharpness));
	Super::EndPlay(reason);
}
