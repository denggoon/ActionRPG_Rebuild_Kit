#include "CameraSettingsPreset.h"
#include "CameraSetting.h"
#include "CameraOcclusionComponent.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SWindow.h"
#include "GenericPlatform/GenericWindow.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <commdlg.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

bool FCameraSettingsPreset::MigrateOcclusionDisplay(TMap<FName, float>& values, FString& error)
{
    auto const validToggle = [&values](FName const key)
    {
        return values.Contains(key) && (values[key] == 0.0F || values[key] == 1.0F);
    };
    if (values.Contains(TEXT("OcclusionDisplay")) || !validToggle(TEXT("OcclusionFade"))
        || !validToggle(TEXT("OcclusionMode")) || !validToggle(TEXT("OcclusionSilhouette")))
    {
        error = TEXT("이전 가림 표시 설정이 올바르지 않습니다.");
        return false;
    }
    auto const mode = UCameraOcclusionComponent::DecodeLegacyDisplay(values[TEXT("OcclusionFade")],
        values[TEXT("OcclusionMode")], values[TEXT("OcclusionSilhouette")]);
    values.Add(TEXT("OcclusionDisplay"), mode);
    values[TEXT("OcclusionFade")] = (mode == 1.0F || mode == 2.0F) ? 1.0F : 0.0F;
    values[TEXT("OcclusionMode")] = mode == 2.0F ? 1.0F : 0.0F;
    values[TEXT("OcclusionSilhouette")] = mode == 4.0F ? 1.0F : 0.0F;
    return true;
}

bool FCameraSettingsPreset::Validate(TMap<FName, float> const& values, FString& error)
{
	error.Reset();
	auto const settings = GetCameraSettings();
	if (values.Num() != settings.Num())
	{
		error = TEXT("카메라 설정 항목이 누락되었거나 지원하지 않는 항목이 있습니다.");
		return false;
	}
	for (auto const& setting : settings)
	{
		if (!values.Contains(setting._id) || !FMath::IsFinite(values[setting._id])
			|| values[setting._id] < setting._minimum || values[setting._id] > setting._maximum)
		{
			error = setting._label + TEXT(" 값이 없거나 허용 범위를 벗어났습니다.");
			return false;
		}
	}
	for (auto const& setting : settings)
	{
		if (!GetCameraSettingChoices(setting._id).IsEmpty() && values[setting._id] != FMath::RoundToFloat(values[setting._id]))
		{
			error = setting._label + TEXT(" 선택값이 올바르지 않습니다.");
			return false;
		}
	}
	if (values[TEXT("AngleEnd")] - values[TEXT("AngleStart")] < 1)
	{
		error = TEXT("각도 변화 완료는 시작보다 최소 1% 커야 합니다.");
		return false;
	}
	if (values[TEXT("MinPitch")] >= values[TEXT("MaxPitch")]
		|| values[TEXT("Pitch")] < values[TEXT("MinPitch")]
		|| values[TEXT("Pitch")] > values[TEXT("MaxPitch")]
		|| values[TEXT("LockDistance")] > values[TEXT("LockMaxDistance")])
	{
		error = TEXT("상하 각도 또는 주목 거리의 최소·최대 설정이 맞지 않습니다.");
		return false;
	}
	return true;
}

bool FCameraSettingsPreset::Save(FString const& path, TMap<FName, float> const& values, FString& error)
{
	if (!Validate(values, error))
	{
		return false;
	}
	auto const root = MakeShared<FJsonObject>();
	root->SetStringField(TEXT("format"), TEXT("MMO.CameraSettings"));
	root->SetNumberField(TEXT("version"), 9);
	auto const settings = MakeShared<FJsonObject>();
	auto const labels = MakeShared<FJsonObject>();
	for (auto const& setting : GetCameraSettings())
	{
		settings->SetNumberField(setting._id.ToString(), values[setting._id]);
		labels->SetStringField(setting._id.ToString(), setting._label);
	}
	root->SetObjectField(TEXT("settings"), settings);
	root->SetObjectField(TEXT("labels"), labels);
	FString json;
	if (!FJsonSerializer::Serialize(root, TJsonWriterFactory<>::Create(&json))
		|| !FFileHelper::SaveStringToFile(json, *path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		error = TEXT("파일을 저장하지 못했습니다. 저장 위치와 쓰기 권한을 확인해 주세요.");
		return false;
	}
	return true;
}

bool FCameraSettingsPreset::Load(FString const& path, TMap<FName, float>& values, FString& error)
{
	error.Reset();
	constexpr int64 maximumBytes = 64 * 1024;
	auto const size = IFileManager::Get().FileSize(*path);
	FString json;
	if (size <= 0 || size > maximumBytes || !FFileHelper::LoadFileToString(json, *path))
	{
		error = TEXT("파일을 읽을 수 없거나 파일 크기가 올바르지 않습니다.");
		return false;
	}
	TSharedPtr<FJsonObject> root;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json), root) || !root.IsValid())
	{
		error = TEXT("올바른 JSON 텍스트 파일이 아닙니다.");
		return false;
	}
	FString format;
	double version = 0;
	if (!root->TryGetStringField(TEXT("format"), format) || format != TEXT("MMO.CameraSettings")
		|| !root->HasTypedField<EJson::Number>(TEXT("version"))
		|| !root->TryGetNumberField(TEXT("version"), version) || (version < 1 || version > 9 || version != FMath::FloorToDouble(version))
		|| !root->HasTypedField<EJson::Object>(TEXT("settings")))
	{
		error = TEXT("지원하는 카메라 설정 파일이나 버전이 아닙니다.");
		return false;
	}
	auto const object = root->GetObjectField(TEXT("settings"));
	auto const descriptors = GetCameraSettings();
	auto const extensions = GetLegacyCameraExtensions();
	TMap<FName, float> const occlusion = {
#define CAMERA_REVIEW_SETTING(id, label, group, minimum, maximum, step, value, initial) {TEXT(#id), initial},
#include "CameraOcclusionSettings.inl"
#undef CAMERA_REVIEW_SETTING
	};
	TMap<FName, float> const recovery = {
#define CAMERA_REVIEW_SETTING(id, label, group, minimum, maximum, step, value, initial) {TEXT(#id), initial},
#include "CameraRecoverySettings.inl"
#undef CAMERA_REVIEW_SETTING
	};
	// 버전 5의 근접 대응 값은 호환 검증만 하고 현재 설정에는 적용하지 않는다.
	TMap<FString, FVector2D> const retired = {
		{TEXT("NearGuard"), FVector2D(0, 1)}, {TEXT("NearFade"), FVector2D(0, 1)},
		{TEXT("NearMargin"), FVector2D(0, 40)}, {TEXT("NearRelease"), FVector2D(.1, 2)}
	};
	auto const missing = (version >= 4 && version <= 8 ? 1 : 0) + (version>=2 && version<=7 ? 2 : 0) + (version == 1 ? extensions.Num() : version == 2 ? occlusion.Num() : version == 3 ? recovery.Num() + 1 : 0) + (version >= 2 && version <= 6 ? 2 : 0);
	auto const expected = descriptors.Num() - missing + (version == 5 ? retired.Num() : 0);
	if (object->Values.Num() != expected)
	{
		error = TEXT("카메라 설정 항목이 누락되었거나 지원하지 않는 항목이 있습니다.");
		return false;
	}
	if (version == 5)
	{
		for (auto const& entry : retired)
		{
			double number = 0;
			if (!object->HasTypedField<EJson::Number>(entry.Key) || !object->TryGetNumberField(entry.Key, number)
				|| !FMath::IsFinite(number) || number < entry.Value.X || number > entry.Value.Y
				|| ((entry.Key == TEXT("NearGuard") || entry.Key == TEXT("NearFade")) && number != FMath::RoundToDouble(number)))
			{
				error = TEXT("이전 근접 구조물 설정 값이 올바르지 않습니다.");
				return false;
			}
		}
	}
	TMap<FName, float> candidate;
	for (auto const& setting : descriptors)
	{
		if (version <= 8 && setting._id == TEXT("OcclusionDisplay"))
        {
            continue;
        }
        if ((version <= 7 && (setting._id == TEXT("DragYawLock") || setting._id == TEXT("DragPitchLock"))) || (version <= 6 && (setting._id == TEXT("Projection") || setting._id == TEXT("OrthoWidth"))) || (version == 1 && extensions.Contains(setting._id)) || (version == 2 && occlusion.Contains(setting._id))
			|| (version == 3 && recovery.Contains(setting._id)))
		{
			candidate.Add(setting._id, extensions[setting._id]);
			continue;
		}
		double number = 0;
        if (!object->HasTypedField<EJson::Number>(setting._id.ToString())
			|| !object->TryGetNumberField(setting._id.ToString(), number) || !FMath::IsFinite(number)
			|| number < setting._minimum || number > setting._maximum)
		{
			error = setting._label + TEXT(" 값이 없거나 허용 범위를 벗어났습니다.");
			return false;
		}
		candidate.Add(setting._id, static_cast<float>(number));
	}
	if ((version <= 8 && !MigrateOcclusionDisplay(candidate, error)) || !Validate(candidate, error))
	{
		return false;
	}
	values = MoveTemp(candidate);
	return true;
}

bool FCameraSettingsPreset::ChooseFile(bool const save, FString& path, FString& error, FString const& kind, FString const& folder)
{
	path.Reset();
	error.Reset();
#if PLATFORM_WINDOWS
	auto const directory = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / folder);
	IFileManager::Get().MakeDirectory(*directory, true);
	TArray<TCHAR> buffer;
	buffer.SetNumZeroed(32768);
	if (save)
	{
		FCString::Strncpy(buffer.GetData(), folder == TEXT("CameraPresets") ? TEXT("CameraSettings.json") : folder == TEXT("GraphicsPresets") ? TEXT("GraphicsSettings.json") : TEXT("TimeOfDay.json"), buffer.Num());
	}
	OPENFILENAMEW dialog{};
	dialog.lStructSize = sizeof(dialog);
	if (IsValid(GEngine) && IsValid(GEngine->GameViewport))
	{
		auto const window = GEngine->GameViewport->GetWindow();
		if (window.IsValid() && window->GetNativeWindow().IsValid())
		{
			dialog.hwndOwner = static_cast<HWND>(window->GetNativeWindow()->GetOSWindowHandle());
		}
	}
	dialog.lpstrFilter = TEXT("설정 파일 (*.json)\0*.json\0텍스트 파일 (*.txt)\0*.txt\0모든 파일 (*.*)\0*.*\0\0");
	dialog.lpstrFile = buffer.GetData();
	dialog.nMaxFile = buffer.Num();
	dialog.lpstrInitialDir = *directory;
	dialog.lpstrDefExt = TEXT("json");
	auto const title = kind + (save ? TEXT(" 설정 내보내기") : TEXT(" 설정 불러오기"));
	dialog.lpstrTitle = *title;
	dialog.Flags = OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR
		| (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
	auto const selected = save ? GetSaveFileNameW(&dialog) : GetOpenFileNameW(&dialog);
	if (selected != 0)
	{
		path = buffer.GetData();
		return true;
	}
	if (CommDlgExtendedError() != 0)
	{
		error = TEXT("파일 선택 창을 열지 못했습니다.");
	}
#else
	error = TEXT("파일 선택은 현재 Windows에서 지원합니다.");
#endif
	return false;
}
