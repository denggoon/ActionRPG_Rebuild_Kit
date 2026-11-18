#include "GraphicsSettingsComponent.h"
#include "GraphicsSetting.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

bool UGraphicsSettingsComponent::Validate(FGraphicsReviewState const& state, FString& error)
{
	error.Reset();
	if (state._style < 0 || state._style >= 4 || state._styles.Num() != 4)
	{
		error = TEXT("그래픽 프리셋에는 네 스타일과 올바른 선택값이 필요합니다.");
		return false;
	}
	if (state._userPresets.Num() > 32 || state._selectedUser < INDEX_NONE || state._selectedUser >= state._userPresets.Num())
	{
		error = TEXT("사용자 프리셋 개수 또는 선택값이 올바르지 않습니다.");
		return false;
	}
	TArray<FGraphicsStyleValues> all = state._styles;
	TSet<FString> names;
	for (int32 index = 0; index < 4; ++index)
	{
		names.Add(GetGraphicsStyleName(index).ToLower());
	}
	for (auto const& preset : state._userPresets)
	{
		auto const name = preset._name.TrimStartAndEnd();
		if (name.IsEmpty() || name != preset._name || name.Len() > 40 || name.Contains(TEXT("\n")) || name.Contains(TEXT("\r")) || names.Contains(name.ToLower()))
		{
			error = TEXT("사용자 프리셋 이름이 잘못되었거나 중복됩니다.");
			return false;
		}
		names.Add(name.ToLower());
		all.Add(preset._settings);
		if (preset._hasDraft)
		{
			all.Add(preset._draft);
		}
	}
	if (state._selectedUser != INDEX_NONE)
	{
		all.Add(state._userWorking);
	}
	for (auto const& style : all)
	{
		if (style._values.Num() != GetGraphicsSettings().Num())
		{
			error = TEXT("그래픽 설정 항목이 누락되었거나 지원하지 않는 항목이 있습니다.");
			return false;
		}
		for (auto const& setting : GetGraphicsSettings())
		{
			if (!style._values.Contains(setting._id) || !FMath::IsFinite(style._values[setting._id]) || style._values[setting._id] < setting._minimum || style._values[setting._id] > setting._maximum)
			{
				error = setting._label + TEXT(" 값이 없거나 허용 범위를 벗어났습니다.");
				return false;
			}
			if (setting._step == 1 && style._values[setting._id] != FMath::RoundToFloat(style._values[setting._id]))
			{
				error = setting._label + TEXT(" 선택값은 정수여야 합니다.");
				return false;
			}
		}
		if (style._values[TEXT("Watercolor")] != FMath::RoundToFloat(style._values[TEXT("Watercolor")]))
		{
			error = TEXT("수채화 지면 선택값은 0 또는 1이어야 합니다.");
			return false;
		}
		if (style._values[TEXT("BackgroundMax")] - style._values[TEXT("BackgroundMin")] < .0009F)
		{
			error = TEXT("배경 음영 상한은 하한보다 커야 합니다.");
			return false;
		}
	}
	return true;
}

bool UGraphicsSettingsComponent::Save(FString const& path, FGraphicsReviewState const& state, FString& error)
{
	if (!Validate(state, error))
	{
		return false;
	}
	auto const root = MakeShared<FJsonObject>();
	root->SetStringField(TEXT("format"), TEXT("MMO.GraphicsSettings"));
	root->SetNumberField(TEXT("version"), 3);
	root->SetNumberField(TEXT("selectedStyle"), state._style);
	TArray<TSharedPtr<FJsonValue>> styles;
	for (int32 index = 0; index < 4; ++index)
	{
		auto const entry = MakeShared<FJsonObject>();
		entry->SetStringField(TEXT("name"), GetGraphicsStyleName(index));
		auto const values = MakeShared<FJsonObject>();
		for (auto const& setting : GetGraphicsSettings())
		{
			values->SetNumberField(setting._id.ToString(), state._styles[index]._values[setting._id]);
		}
		entry->SetObjectField(TEXT("settings"), values);
		styles.Add(MakeShared<FJsonValueObject>(entry));
	}
	root->SetArrayField(TEXT("styles"), styles);
	auto const serializeValues = [](FGraphicsStyleValues const& settings)
	{
		auto const object = MakeShared<FJsonObject>();
		for (auto const& pair : settings._values)
		{
			object->SetNumberField(pair.Key.ToString(), pair.Value);
		}
		return object;
	};
	TArray<TSharedPtr<FJsonValue>> users;
	for (auto const& preset : state._userPresets)
	{
		auto const entry = MakeShared<FJsonObject>();
		entry->SetStringField(TEXT("name"), preset._name);
		entry->SetObjectField(TEXT("settings"), serializeValues(preset._settings));
		if (preset._hasDraft)
		{
			entry->SetObjectField(TEXT("draft"), serializeValues(preset._draft));
		}
		users.Add(MakeShared<FJsonValueObject>(entry));
	}
	root->SetArrayField(TEXT("userPresets"), users);
	root->SetNumberField(TEXT("selectedUser"), state._selectedUser);
	if (state._selectedUser != INDEX_NONE)
	{
		root->SetObjectField(TEXT("userWorking"), serializeValues(state._userWorking));
	}
	FString json;
	if (!FJsonSerializer::Serialize(root, TJsonWriterFactory<>::Create(&json)) || !FFileHelper::SaveStringToFile(json, *path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		error = TEXT("그래픽 설정을 저장하지 못했습니다. 저장 위치와 권한을 확인해 주세요.");
		return false;
	}
	return true;
}

bool UGraphicsSettingsComponent::Load(FString const& path, FGraphicsReviewState& state, FString& error) const
{
	error.Reset();
	auto const size = IFileManager::Get().FileSize(*path);
	FString json;
	TSharedPtr<FJsonObject> root;
	if (size <= 0 || size > 256 * 1024 || !FFileHelper::LoadFileToString(json, *path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json), root) || !root.IsValid())
	{
		error = TEXT("그래픽 설정 파일을 읽을 수 없거나 JSON 형식이 올바르지 않습니다.");
		return false;
	}
	if (!root->HasTypedField<EJson::String>(TEXT("format")) || root->GetStringField(TEXT("format")) != TEXT("MMO.GraphicsSettings") || !root->HasTypedField<EJson::Number>(TEXT("version")) || (root->GetNumberField(TEXT("version")) != 1 && root->GetNumberField(TEXT("version")) != 2 && root->GetNumberField(TEXT("version")) != 3) || !root->HasTypedField<EJson::Number>(TEXT("selectedStyle")) || !root->HasTypedField<EJson::Array>(TEXT("styles")))
	{
		error = TEXT("지원하지 않는 그래픽 설정 파일입니다. 카메라·TOD 파일은 불러올 수 없습니다.");
		return false;
	}
	auto const styleNumber = root->GetNumberField(TEXT("selectedStyle"));
	auto const entries = root->GetArrayField(TEXT("styles"));
	if (!FMath::IsFinite(styleNumber) || styleNumber < 0 || styleNumber > 3 || styleNumber != FMath::FloorToDouble(styleNumber) || entries.Num() != 4)
	{
		error = TEXT("선택한 스타일 또는 스타일 개수가 올바르지 않습니다.");
		return false;
	}
	FGraphicsReviewState candidate;
	candidate._style = static_cast<int32>(styleNumber);
	for (auto const& entry : entries)
	{
		if (!entry.IsValid() || entry->Type != EJson::Object || !entry->AsObject()->HasTypedField<EJson::Object>(TEXT("settings")))
		{
			error = TEXT("스타일별 설정 형식이 올바르지 않습니다.");
			return false;
		}
		auto const values = entry->AsObject()->GetObjectField(TEXT("settings"));
		FGraphicsStyleValues style;
		for (auto const& value : values->Values)
		{
			if (!value.Value.IsValid() || value.Value->Type != EJson::Number)
			{
				error = TEXT("그래픽 설정값은 숫자여야 합니다.");
				return false;
			}
			style._values.Add(FName(value.Key), static_cast<float>(value.Value->AsNumber()));
		}
		candidate._styles.Add(MoveTemp(style));
	}
	if (root->GetNumberField(TEXT("version")) == 1)
	{
		for (int32 index = 0; index < 4; ++index)
		{
			auto& values = candidate._styles[index]._values;
			if (values.Num() != 19)
			{
				error = TEXT("이전 설정 파일의 항목 개수가 올바르지 않습니다.");
				return false;
			}
			for (auto const id : {TEXT("PcMode"), TEXT("SurfaceMode"), TEXT("BackgroundMode"), TEXT("ColorProfile"), TEXT("TerrainPalette")})
			{
				if (values.Contains(id))
				{
					error = TEXT("이전 설정 파일에 지원하지 않는 항목이 있습니다.");
					return false;
				}
				values.Add(id, index);
			}
			values.Add(TEXT("Foliage"), index == 3 ? 1 : 0);
		}
	}
	else
	{
		if (!root->HasTypedField<EJson::Array>(TEXT("userPresets")) || !root->HasTypedField<EJson::Number>(TEXT("selectedUser")))
		{
			error = TEXT("사용자 프리셋 정보가 없습니다.");
			return false;
		}
		auto const selected = root->GetNumberField(TEXT("selectedUser"));
		if (!FMath::IsFinite(selected) || selected < -1 || selected > 31 || selected != FMath::FloorToDouble(selected))
		{
			error = TEXT("사용자 프리셋 선택값이 올바르지 않습니다.");
			return false;
		}
		candidate._selectedUser = static_cast<int32>(selected);
		auto const readValues = [](TSharedPtr<FJsonObject> const& object, FGraphicsStyleValues& settings)
		{
			for (auto const& pair : object->Values)
			{
				if (!pair.Value.IsValid() || pair.Value->Type != EJson::Number)
				{
					return false;
				}
				settings._values.Add(FName(pair.Key), static_cast<float>(pair.Value->AsNumber()));
			}
			return true;
		};
		for (auto const& entry : root->GetArrayField(TEXT("userPresets")))
		{
			if (!entry.IsValid() || entry->Type != EJson::Object || !entry->AsObject()->HasTypedField<EJson::String>(TEXT("name")) || !entry->AsObject()->HasTypedField<EJson::Object>(TEXT("settings")))
			{
				error = TEXT("사용자 프리셋 형식이 올바르지 않습니다.");
				return false;
			}
			FGraphicsUserPreset preset;
			preset._name = entry->AsObject()->GetStringField(TEXT("name"));
			if (!readValues(entry->AsObject()->GetObjectField(TEXT("settings")), preset._settings))
			{
				error = TEXT("사용자 프리셋 설정값은 숫자여야 합니다.");
				return false;
			}
			if (entry->AsObject()->HasField(TEXT("draft")))
			{
				if (!entry->AsObject()->HasTypedField<EJson::Object>(TEXT("draft")) || !readValues(entry->AsObject()->GetObjectField(TEXT("draft")), preset._draft))
				{
					error = TEXT("사용자 프리셋의 편집 중인 값이 올바르지 않습니다.");
					return false;
				}
				preset._hasDraft = true;
			}
			candidate._userPresets.Add(MoveTemp(preset));
		}
		if (candidate._selectedUser != INDEX_NONE && (!root->HasTypedField<EJson::Object>(TEXT("userWorking")) || !readValues(root->GetObjectField(TEXT("userWorking")), candidate._userWorking)))
		{
			error = TEXT("사용자 프리셋 조정값이 없습니다.");
			return false;
		}
	}
	if (root->GetNumberField(TEXT("version")) < 3)
	{
		for (int32 index = 0; index < 4; ++index)
		{
			if (!UpgradeValues(candidate._styles[index], 2, index, error))
			{
				return false;
			}
		}
		for (auto& preset : candidate._userPresets)
		{
			if (!UpgradeValues(preset._settings, 2, candidate._style, error) || (preset._hasDraft && !UpgradeValues(preset._draft, 2, candidate._style, error)))
			{
				return false;
			}
		}
		if (candidate._selectedUser != INDEX_NONE && !UpgradeValues(candidate._userWorking, 2, candidate._style, error))
		{
			return false;
		}
	}
	if (!Validate(candidate, error))
	{
		return false;
	}
	state = MoveTemp(candidate);
	return true;
}

bool UGraphicsSettingsComponent::ExportPreset(FString const& path, FString& error) const
{
	return Save(path, Active(), error);
}

bool UGraphicsSettingsComponent::ImportPreset(FString const& path, FString& error)
{
	FGraphicsReviewState candidate;
	if (!Load(path, candidate, error))
	{
		return false;
	}
	_undo = _candidate;
	_undoDefaults = _viewingDefaults;
	_hasUndo = true;
	_candidate = MoveTemp(candidate);
	_viewingDefaults = false;
	ApplySelection();
	return true;
}
