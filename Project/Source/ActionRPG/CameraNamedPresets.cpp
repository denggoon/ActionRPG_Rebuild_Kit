#include "CameraNamedPresets.h"
#include "CameraSettingsPreset.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

TMap<FName, float> FCameraNamedPresets::Imported(TMap<FName, float> const& baseline)
{
    auto values = baseline;
#define CAMERA_IMPORTED_VALUE(id, value) values.Add(TEXT(#id),value);
#include "CameraImportedDefault.inl"
#undef CAMERA_IMPORTED_VALUE
    // 전달받은 구도를 유지하면서 구조물 충돌 옵션은 끈다.
    values[TEXT("CollisionEnabled")] = 0;
    return values;
}

TMap<FName, float> FCameraNamedPresets::HighAngle(TMap<FName, float> const& baseline)
{
	auto reference = baseline;
	// 영상의 렌즈 정보가 없으므로 높은 사선 구도를 기존 값으로 근사한다.
	for (auto const& pair : TMap<FName, float>{{TEXT("Zoom"),-1},{TEXT("Orbit"),0},{TEXT("Pitch"),60},{TEXT("Fov"),38},
		{TEXT("OffsetX"),-700},{TEXT("OffsetY"),-700},{TEXT("OffsetZ"),1200},
		{TEXT("TrackingX"),0},{TEXT("TrackingY"),0},{TEXT("TrackingZ"),0},
		{TEXT("AutoAngle"),0},{TEXT("TrackHorizontal"),10},{TEXT("TrackVertical"),8},
        {TEXT("CollisionEnabled"),0},{TEXT("DragYawLock"),0},{TEXT("DragPitchLock"),1}})
	{
		reference[pair.Key] = pair.Value;
	}
	reference[TEXT("MinPitch")] = FMath::Min(reference[TEXT("MinPitch")],60.0F);
	reference[TEXT("MaxPitch")] = FMath::Max(reference[TEXT("MaxPitch")],60.0F);
	return reference;
}

TArray<FCameraNamedPreset> FCameraNamedPresets::BuiltIns(TMap<FName, float> const& defaults, TMap<FName, float> const& legacy)
{
	auto const high = HighAngle(legacy);
    TArray<FCameraNamedPreset> presets{{TEXT("사용자 설정 · 넓은 사선"),defaults,defaults,true},{TEXT("기존 카메라 · 탐험"),legacy,legacy,true},{TEXT("참고 영상 · 높은 사선"),high,high,true}};
    auto const add = [&](FString const& name, float const pitch, float const fov, float const distance, bool const orthographic = false)
    {
        auto values = defaults;
        // 거리와 각도를 독립 비교하고 가림 처리·입력 감도는 현재 기본값을 공유한다.
        auto const offset = FVector(defaults[TEXT("OffsetX")],defaults[TEXT("OffsetY")],defaults[TEXT("OffsetZ")]).GetSafeNormal()*distance;
        values[TEXT("Zoom")] = 0;
        values[TEXT("Pitch")] = pitch;
        values[TEXT("Fov")] = fov;
        values[TEXT("OffsetX")] = offset.X;
        values[TEXT("OffsetY")] = offset.Y;
        values[TEXT("OffsetZ")] = offset.Z;
        values[TEXT("AutoAngle")] = 0;
        values[TEXT("Projection")] = orthographic ? 1 : 0;
        values[TEXT("OrthoWidth")] = 2400;
        values[TEXT("MinPitch")] = FMath::Min(values[TEXT("MinPitch")],pitch);
        values[TEXT("MaxPitch")] = FMath::Max(values[TEXT("MaxPitch")],pitch);
        presets.Add({name,values,values,true});
    };
    // 게임명은 구도의 참고 대상이며 해당 게임의 실제 카메라 수치가 아니다.
    add(TEXT("균형형 · 일반 플레이 (파이널 판타지 XIV 참고)"),35,55,1000);
    add(TEXT("액션형 · 근접 전투 (검은사막 참고)"),25,60,750);
    add(TEXT("탐험형 · 낮은 시선 (길드워 2 참고)"),20,65,1100);
    add(TEXT("전술형 · 높은 사선 (로스트아크 참고)"),55,55,1700);
    add(TEXT("광역형 · 전장 관찰 (파이널 판타지 XIV 전투 참고)"),45,70,1900);
    add(TEXT("탑뷰형 · 지형 판독 (실험용)"),75,45,1800);
    add(TEXT("직교 사선 · 공간 비교 (실험용)"),45,60,1400,true);
    for (auto& preset : presets)
    {
        preset._values[TEXT("CollisionEnabled")] = 0;
        preset._draft[TEXT("CollisionEnabled")] = 0;
    }
    return presets;
}

bool FCameraNamedPresets::ValidateName(FString const& name, TArray<FCameraNamedPreset> const& presets, int32 const ignored, FString& error)
{
	error.Reset();
	if (name.IsEmpty() || name.Len()>40 || name!=name.TrimStartAndEnd())
	{
		error = TEXT("이름은 앞뒤 공백 없이 1~40자로 입력해 주세요.");
		return false;
	}
	for (auto const character : name)
	{
		if (FChar::IsControl(character))
		{
			error = TEXT("이름에는 줄바꿈이나 제어 문자를 사용할 수 없습니다.");
			return false;
		}
	}
	for (int32 index=0;index<presets.Num();++index)
	{
		if (index!=ignored && presets[index]._name.Equals(name,ESearchCase::IgnoreCase))
		{
			error = TEXT("같은 이름의 프리셋이 있습니다.");
			return false;
		}
	}
	return true;
}

bool FCameraNamedPresets::Save(FString const& path, TArray<FCameraNamedPreset> const& presets, FString& error)
{
	error.Reset();
	if (presets.IsEmpty() || presets.FilterByPredicate([](FCameraNamedPreset const& preset){return !preset._builtIn;}).Num()>32)
	{
		error = TEXT("사용자 프리셋은 최대 32개까지 저장할 수 있습니다.");
		return false;
	}
	TArray<TSharedPtr<FJsonValue>> users;
	for (int32 index=0;index<presets.Num();++index)
	{
		auto const& preset = presets[index];
		if (!ValidateName(preset._name,presets,index,error) || !FCameraSettingsPreset::Validate(preset._values,error))
		{
			return false;
		}
		if (preset._builtIn)
		{
			continue;
		}
		auto const entry = MakeShared<FJsonObject>();
		entry->SetStringField(TEXT("name"),preset._name);
		auto const values = MakeShared<FJsonObject>();
		for (auto const& pair : preset._values)
		{
			values->SetNumberField(pair.Key.ToString(),pair.Value);
		}
		entry->SetObjectField(TEXT("settings"),values);
		users.Add(MakeShared<FJsonValueObject>(entry));
	}
	auto const root = MakeShared<FJsonObject>();
	root->SetStringField(TEXT("format"),TEXT("MMO.CameraPresetLibrary"));
	root->SetNumberField(TEXT("version"),1);
	root->SetNumberField(TEXT("settingsVersion"),9);
	root->SetArrayField(TEXT("presets"),users);
	FString json;
	auto const temporary = path+TEXT(".tmp");
	if (!IFileManager::Get().MakeDirectory(*FPaths::GetPath(path),true)
		|| !FJsonSerializer::Serialize(root,TJsonWriterFactory<>::Create(&json))
		|| !FFileHelper::SaveStringToFile(json,*temporary,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
		|| !IFileManager::Get().Move(*path,*temporary,true,true))
	{
		error = TEXT("프리셋 목록을 저장하지 못했습니다. 저장 위치의 쓰기 권한을 확인해 주세요.");
		return false;
	}
	return true;
}

bool FCameraNamedPresets::Load(FString const& path, TArray<FCameraNamedPreset>& presets, FString& error)
{
	error.Reset();
	auto const bytes = IFileManager::Get().FileSize(*path);
	FString json;
	TSharedPtr<FJsonObject> root;
	if (bytes<=0 || bytes>512*1024 || !FFileHelper::LoadFileToString(json,*path)
		|| !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json),root) || !root.IsValid())
	{
		error = TEXT("카메라 프리셋 목록 파일을 읽지 못했습니다. 원본 파일은 유지합니다.");
		return false;
	}
	FString format;
	double version = 0;
	double settingsVersion = 0;
	if (!root->TryGetStringField(TEXT("format"),format) || format!=TEXT("MMO.CameraPresetLibrary")
		|| !root->TryGetNumberField(TEXT("version"),version) || version!=1
		|| !root->TryGetNumberField(TEXT("settingsVersion"),settingsVersion) || (settingsVersion!=6 && settingsVersion!=7 && settingsVersion!=8 && settingsVersion!=9)
		|| !root->HasTypedField<EJson::Array>(TEXT("presets")) || root->GetArrayField(TEXT("presets")).Num()>32)
	{
		error = TEXT("지원하지 않는 카메라 프리셋 목록입니다.");
		return false;
	}
	auto candidate = presets.FilterByPredicate([](FCameraNamedPreset const& preset){return preset._builtIn;});
	for (auto const& value : root->GetArrayField(TEXT("presets")))
	{
		if (!value.IsValid() || value->Type!=EJson::Object)
		{
			error = TEXT("프리셋 항목 형식이 올바르지 않습니다.");
			return false;
		}
		auto const entry = value->AsObject();
		FCameraNamedPreset preset;
		if (!entry->TryGetStringField(TEXT("name"),preset._name) || !ValidateName(preset._name,candidate,INDEX_NONE,error)
			|| !entry->HasTypedField<EJson::Object>(TEXT("settings")))
		{
			if (error.IsEmpty())
			{
				error = TEXT("프리셋 이름 또는 수치가 없습니다.");
			}
			return false;
		}
		for (auto const& pair : entry->GetObjectField(TEXT("settings"))->Values)
		{
			double number = 0;
			if (pair.Value->Type!=EJson::Number || !pair.Value->TryGetNumber(number) || !FMath::IsFinite(number))
			{
				error = TEXT("카메라 수치는 유효한 숫자여야 합니다.");
				return false;
			}
			preset._values.Add(FName(*pair.Key),static_cast<float>(number));
		}
		if (settingsVersion==6)
		{
			if (preset._values.Contains(TEXT("Projection")) || preset._values.Contains(TEXT("OrthoWidth")))
			{
				error = TEXT("이전 형식에 지원하지 않는 투영 항목이 있습니다.");
				return false;
			}
			preset._values.Add(TEXT("Projection"),0);
			preset._values.Add(TEXT("OrthoWidth"),1900);
		}
        if (settingsVersion<=7)
        {
            if (preset._values.Contains(TEXT("DragYawLock")) || preset._values.Contains(TEXT("DragPitchLock")))
            {
                error=TEXT("이전 형식에 지원하지 않는 드래그 잠금 항목이 있습니다.");
                return false;
            }
            preset._values.Add(TEXT("DragYawLock"),0);
            preset._values.Add(TEXT("DragPitchLock"),0);
        }
		if ((settingsVersion <= 8 && !FCameraSettingsPreset::MigrateOcclusionDisplay(preset._values, error))
            || !FCameraSettingsPreset::Validate(preset._values,error))
		{
			return false;
		}
		preset._draft = preset._values;
		candidate.Add(MoveTemp(preset));
	}
	presets = MoveTemp(candidate);
	return true;
}

